// Fuel level, turn signals, headlights and dimmer wheel -> RealDash (RealDash CAN protocol 0x44 over USB serial, 115200 baud)
// Board: Arduino Nano Every (Arduino IDE board name: "Arduino Nano Every")
// Car: 2010 Hyundai Genesis Coupe (BK1). Any resistive sender works if you change OHM_FULL / OHM_EMPTY.
// Fuel wiring: 5V -- 470 ohm resistor -- A0. Fuel signal wire -> A0. Fuel ground wire -> GND.
// Turn signal wiring (optional): left wire -- 33k resistor -- D3, and D3 -- 10k resistor -- GND.
//                                right wire -- 33k resistor -- D6, and D6 -- 10k resistor -- GND.
// Headlight wiring (optional): high beam wire -- 33k resistor -- D8, and D8 -- 10k resistor -- GND.
//                              lights-on wire -- 33k resistor -- D11, and D11 -- 10k resistor -- GND.
//                              The lights-on wire is live with the parking lights or the headlights.
// Dimmer wheel wiring (optional): dimmer wire -- 33k resistor -- A7, and A7 -- 10k resistor -- GND.
//                              The wheel controls the ground side of the dash lights, so this wire should read near 0 V
//                              at full bright and more as it dims. It means nothing while the lights are off.
//         D3, D6, D8 and D11 are used because this board can also measure voltage on them. Other D pins won't work.
//         The factory cluster must be unplugged. Never connect 12 V straight to any Arduino pin.
//
// Frame 3200, ten times a second: bytes 0-1 fuel % x10 (holds the last good level if the fuel wire fails),
//   bytes 2-3 sender ohms x10 (6500 = wire open), bytes 4-5 raw ADC, byte 6 lights on (0 or 1), byte 7 unused.
// Frame 3201, ten times a second and as soon as a lamp changes:
//   byte 0 lamps (bit 0 = left, bit 1 = right, bit 2 = high beam, bit 3 = lights on), byte 1 fuel wire (bit 0 = open, bit 1 = shorted to ground),
//   bytes 2-3 unsmoothed sender ohms x10, byte 4 left lit (0 or 1), byte 5 right lit (0 or 1), byte 6 high beam (0 or 1),
//   byte 7 format version.
// Frame 3202, ten times a second: the dimmer wire, averaged over the last tenth of a second.
//   bytes 0-1 average reading x10 (0 to 10230), bytes 2-3 volts on the car's wire x100 (approximate),
//   bytes 4-5 highest minus lowest single reading (0 to 1023: small = steady voltage, large = pulsed), byte 6 wire fitted (0 or 1),
//   byte 7 format version.

const float R_PULL   = 470.0;  // your resistor: type in what your meter reads from 5V to A0
const float OHM_FULL = 14.0;   // CALIBRATE: sender ohms at full (13.5 in the 2010 shop manual)
const float OHM_EMPTY= 193.0;  // CALIBRATE: sender ohms at empty (193.4 in the 2010 shop manual)
const unsigned long SEND_MS = 100;
const float SMOOTH = 0.02;     // slosh filter, applied ten times a second (about 5 s averaging): smaller = slower/steadier
const float OHM_OPEN = 1000.0; // above this the fuel wire is treated as disconnected
const float OHM_SHORT = 3.0;   // below this the fuel wire is treated as shorted to ground

// Turn signals and headlights, as raw ADC counts behind the 33k / 10k resistors
const int LAMP_ON  = 350;      // about 7.4 V on the car's wire
const int LAMP_OFF = 200;      // about 4.2 V on the car's wire
const unsigned long LAMP_MS = 15;  // a change must last this long to count
const uint8_t FORMAT_VERSION = 1;

// analogRead() on this board only knows A0 to A7: analogRead(3) quietly reads A3, not D3.
// So the lamps are read straight from the chip's own channel for each pin.
// D3 = PF5 = AIN15, D6 = PF4 = AIN14, D8 = PE3 = AIN11, D11 = PE0 = AIN8 (ATmega4809 data sheet and the board's pin file).
struct Lamp { uint8_t pin; uint8_t channel; bool fitted; bool lit; unsigned long since; };
enum { LEFT, RIGHT, HIGH_BEAM, LIGHTS_ON, LAMP_COUNT };
Lamp lamps[LAMP_COUNT] = { {3, 15, false, false, 0}, {6, 14, false, false, 0}, {8, 11, false, false, 0}, {11, 8, false, false, 0} };

// Dimmer wheel. Only the plain reading is sent: the screen decides what counts as bright and dim.
const uint8_t DIM_PIN = A7;                // PD5 = AIN5
const float DIM_VOLTS = 5.0 / 1023.0 * (33.0 + 10.0) / 10.0;  // one ADC count, as volts on the car's wire
bool dimFitted = false;
uint32_t dimSum = 0;
uint16_t dimCount = 0;
int dimMin = 1023, dimMax = 0;

float filtOhm = -1;
float goodPct = 0;
bool wasFault = false;
uint16_t lastAdc = 0;

float readOhms() {
  long sum = 0;
  analogRead(A0);                          // throw away the first reading after changing pins
  for (int i = 0; i < 32; i++) sum += analogRead(A0);
  float adc = sum / 32.0;
  lastAdc = (uint16_t)adc;
  if (adc >= 1022) return 9999;           // open circuit
  return R_PULL * adc / (1023.0 - adc);
}

int readChannel(uint8_t channel) {
  ADC0.MUXPOS = channel;
  ADC0.COMMAND = ADC_STCONV_bm;
  while (!(ADC0.INTFLAGS & ADC_RESRDY_bm)) {}
  return ADC0.RES;                         // reading it also clears the ready flag
}

int readLamp(uint8_t channel) {
  readChannel(channel);                    // throw away the first reading after changing pins
  return readChannel(channel);
}

// With the pull-up on, a pin with its 10k resistor stays low and an empty pin goes to 5 V.
// Empty pins are ignored, so a symbol stays off if its wire is not connected.
bool wireFitted(uint8_t pin, uint8_t channel) {
  pinMode(pin, INPUT_PULLUP);
  delay(20);
  bool fitted = readLamp(channel) < 950;
  pinMode(pin, INPUT);
  delay(20);
  return fitted;
}

// Returns true when the lamp has just changed.
bool updateLamp(Lamp &l) {
  if (!l.fitted) return false;
  int v = readLamp(l.channel);
  bool now = l.lit ? (v > LAMP_OFF) : (v >= LAMP_ON);
  if (now == l.lit) { l.since = millis(); return false; }
  if (millis() - l.since < LAMP_MS) return false;
  l.lit = now;
  l.since = millis();
  return true;
}

void sendFrame(uint32_t id, const uint8_t *d) {
  const uint8_t hdr[4] = {0x44, 0x33, 0x22, 0x11};
  Serial.write(hdr, 4);
  Serial.write((uint8_t*)&id, 4);          // little endian
  Serial.write(d, 8);
}

void sendStatus(float rawOhm) {
  uint16_t o10 = (rawOhm < 6500.0f ? rawOhm : 6500.0f) * 10;
  uint8_t lampBits = 0;
  for (int i = 0; i < LAMP_COUNT; i++) if (lamps[i].lit) lampBits |= 1 << i;
  uint8_t wireBits = (rawOhm > OHM_OPEN ? 1 : 0) | (rawOhm < OHM_SHORT ? 2 : 0);
  uint8_t d[8] = { lampBits, wireBits, (uint8_t)o10, (uint8_t)(o10 >> 8),
                   (uint8_t)(lamps[LEFT].lit ? 1 : 0), (uint8_t)(lamps[RIGHT].lit ? 1 : 0),
                   (uint8_t)(lamps[HIGH_BEAM].lit ? 1 : 0), FORMAT_VERSION };
  sendFrame(3201, d);
}

// Called on every pass of the loop, so a pulsed wire averages out over many readings.
void sampleDimmer() {
  if (!dimFitted) return;
  analogRead(DIM_PIN);                     // throw away the first reading after changing pins
  for (int i = 0; i < 4; i++) {
    int v = analogRead(DIM_PIN);
    dimSum += v;
    dimCount++;
    if (v < dimMin) dimMin = v;
    if (v > dimMax) dimMax = v;
  }
}

void sendDimmer() {
  float avg = dimCount ? (float)dimSum / dimCount : 0;
  uint16_t a10 = avg * 10 + 0.5f, v100 = avg * DIM_VOLTS * 100 + 0.5f;
  uint16_t spread = dimCount ? dimMax - dimMin : 0;
  uint8_t d[8] = { (uint8_t)a10, (uint8_t)(a10 >> 8), (uint8_t)v100, (uint8_t)(v100 >> 8),
                   (uint8_t)spread, (uint8_t)(spread >> 8), (uint8_t)(dimFitted ? 1 : 0), FORMAT_VERSION };
  sendFrame(3202, d);
  dimSum = 0; dimCount = 0; dimMin = 1023; dimMax = 0;
}

void setup() {
  Serial.begin(115200);
  // Measure against the board's 5 V, the same 5 V that feeds the 470 ohm resistor, so the ohms come out right.
  // Don't use DEFAULT here: on the Nano Every that means the chip's 0.55 V reference, not 5 V.
  analogReference(VDD);
  for (int i = 0; i < LAMP_COUNT; i++) lamps[i].fitted = wireFitted(lamps[i].pin, lamps[i].channel);
  dimFitted = wireFitted(DIM_PIN, 5);
}

void loop() {
  static unsigned long last = 0;
  static float ohm = 9999;

  bool changed = false;
  for (int i = 0; i < LAMP_COUNT; i++) if (updateLamp(lamps[i])) changed = true;
  if (changed) sendStatus(ohm);
  sampleDimmer();

  if (millis() - last < SEND_MS) return;
  last = millis();
  ohm = readOhms();
  bool fault = ohm > OHM_OPEN || ohm < OHM_SHORT;
  // Start at the real level, and don't smooth into or out of a failed wire.
  if (filtOhm < 0 || fault || wasFault) filtOhm = ohm;
  else filtOhm += SMOOTH * (ohm - filtOhm);
  wasFault = fault;
  if (!fault) {
    float pct = (OHM_EMPTY - filtOhm) / (OHM_EMPTY - OHM_FULL) * 100.0;
    goodPct = constrain(pct, 0.0f, 100.0f);
  }
  uint16_t p10 = goodPct * 10, o10 = (filtOhm < 6500.0f ? filtOhm : 6500.0f) * 10;
  uint8_t d[8] = { (uint8_t)p10, (uint8_t)(p10 >> 8), (uint8_t)o10, (uint8_t)(o10 >> 8),
                   (uint8_t)lastAdc, (uint8_t)(lastAdc >> 8),
                   (uint8_t)(lamps[LIGHTS_ON].lit ? 1 : 0), 0 };
  sendFrame(3200, d);
  sendStatus(ohm);
  sendDimmer();
}

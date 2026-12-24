// Fuel level sender -> RealDash (RealDash CAN protocol 0x44 over USB serial, 115200 baud)
// Board: Arduino Nano Every (Arduino IDE board name: "Arduino Nano Every")
// Car: 2010 Hyundai Genesis Coupe (BK1). Any resistive sender works if you change OHM_FULL / OHM_EMPTY.
// Wiring: 5V -- 470 ohm resistor -- A0. Fuel signal wire -> A0. Fuel ground wire -> GND.
//         The factory cluster must be unplugged. Never connect 12 V to A0.
// Sends frame id 3200 ten times a second: bytes 0-1 fuel % x10, bytes 2-3 sender ohms x10, bytes 4-5 raw ADC.

const float R_PULL   = 470.0;  // your resistor: type in what your meter reads from 5V to A0
const float OHM_FULL = 14.0;   // CALIBRATE: sender ohms at full (13.5 in the 2010 shop manual)
const float OHM_EMPTY= 193.0;  // CALIBRATE: sender ohms at empty (193.4 in the 2010 shop manual)
const unsigned long SEND_MS = 100;
const float SMOOTH = 0.02;     // slosh filter, applied ten times a second (about 5 s averaging): smaller = slower/steadier
const float OHM_OPEN = 1000.0; // above this the fuel wire is treated as disconnected

float filtOhm = -1;

float readOhms() {
  long sum = 0;
  for (int i = 0; i < 32; i++) sum += analogRead(A0);
  float adc = sum / 32.0;
  if (adc >= 1022) return 9999;           // open circuit
  return R_PULL * adc / (1023.0 - adc);
}

void sendFrame(uint32_t id, const uint8_t *d) {
  const uint8_t hdr[4] = {0x44, 0x33, 0x22, 0x11};
  Serial.write(hdr, 4);
  Serial.write((uint8_t*)&id, 4);          // little endian
  Serial.write(d, 8);
}

void setup() { Serial.begin(115200); analogReference(DEFAULT); }

void loop() {
  static unsigned long last = 0;
  if (millis() - last < SEND_MS) return;
  last = millis();
  float ohm = readOhms();
  // Start at the real level, and don't smooth into or out of a disconnected wire.
  if (filtOhm < 0 || filtOhm > OHM_OPEN || ohm > OHM_OPEN) filtOhm = ohm;
  else filtOhm += SMOOTH * (ohm - filtOhm);
  float pct = (OHM_EMPTY - filtOhm) / (OHM_EMPTY - OHM_FULL) * 100.0;
  pct = constrain(pct, 0.0f, 100.0f);
  uint16_t p10 = pct * 10, o10 = (filtOhm < 6500.0f ? filtOhm : 6500.0f) * 10, raw = analogRead(A0);
  uint8_t d[8] = { (uint8_t)p10, (uint8_t)(p10 >> 8), (uint8_t)o10, (uint8_t)(o10 >> 8),
                   (uint8_t)raw, (uint8_t)(raw >> 8), 0, 0 };
  sendFrame(3200, d);
}

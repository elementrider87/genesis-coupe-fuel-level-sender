# Fuel level, turn signals, headlights and dimmer wheel on a RealDash screen with an Arduino (2010 Hyundai Genesis Coupe)

A small Arduino reads the factory fuel sender and sends the fuel level to a RealDash screen over USB. It can also read the left and right turn signals, the high beams and a lights-on wire for symbols on the screen, and the factory dimmer wheel. It does not touch the engine computer. It is meant for a car where the factory gauge cluster is being removed.

The same guide with a wiring diagram, plus notes for other dashes, is at [gencoupeswaps.com](https://gencoupeswaps.com/guides/fuel-system#fuel-level).

**Status:** earlier versions of this program have run on a real Arduino Nano Every and sent data over USB, but with the voltage mistake described below, so their fuel level was wrong. This version fixes that. It was checked in a computer simulation, then compiled with the Arduino tools and loaded onto a real Nano Every on December 28, 2026. All of its messages came out over USB, but no sensor or car wires were connected, so its fuel reading has not been tested with a real sender or resistor yet. The fuel plug pins, wire colors and quarter-tank reading were checked on a 2010 car. The dimmer pin was checked with a meter on a 2010 car. The turn signal and headlight pins and wire colors come from the 2010 factory wiring diagrams and have not been checked on a car. The full setup, driving with RealDash showing the level and symbols, has not been confirmed yet.

**If you loaded a version from before December 28, 2026, load this one.** The program works out the sender's ohms by comparing the voltage on A0 with the Arduino's 5 V. The older versions compared it with a 0.55 V reference inside the chip instead. A full tank showed about 14%, and from about 3/4 tank down the fuel wire looked disconnected. The turn signal, headlight and dimmer inputs did not work either. Only the program changed: the wiring, the resistors and the RealDash file are the same.

## What to buy

| Part | Notes |
| --- | --- |
| Arduino Nano Every **with headers** (ABX00033) | Pins come already fitted. ABX00028 is the same board without pins, so you would solder them on. |
| Arduino Nano Screw Terminal Adapter (ASX00037) | The Nano plugs in and the car wires go under screws. |
| 470 ohm resistor, 1/4 watt, 1% | One needed, for fuel. |
| 33k ohm and 10k ohm resistors, 1/4 watt | One of each for every light you add: two for the turn signals, two for the headlights. The dimmer wheel needs one of each too. |
| Micro-USB **data** cable | Goes from the Arduino to the screen. Charge-only cables will not work. |
| Wire, heat-shrink, zip ties, foam tape | For the car wires and mounting. |

You also need a multimeter, a computer for loading the program, and an Android screen with RealDash and a free USB port.

## Before you start

- **The factory cluster must stay unplugged.** It cannot share the fuel wire with the Arduino.
- Unplugging it also removes the odometer and the airbag, ABS, brake and other warning lights. On a car still using the factory engine computer, check that the car runs without the cluster first.
- Turn the key off and disconnect the battery negative before unplugging the cluster or joining wires.
- Never connect 12 V straight to any Arduino terminal. The turn signal, headlight and dimmer wires can carry 12 V or more and must go through the resistors shown below.

## Fuel wires

Behind the gauge cluster are two plugs. Use **Connector B, the 20-pin plug on the radio side** (behind the tachometer). The other plug, on the door side, is listed as 18-pin in the shop manual but has 16 slots. It is only used for the left turn signal.

| Cluster plug B | Wire color | What it is | Arduino terminal |
| --- | --- | --- | --- |
| Pin 5 | White | Fuel signal | A0 |
| Pin 4 | Blue | Fuel ground | GND |

Both wires are needed. Use the blue wire for ground, not the car's body.

The resistor goes between the Arduino's **5V** and **A0** terminals. The white wire shares the A0 terminal with one leg of the resistor.

```
Arduino 5V ---[ 470 ohm ]---+--- Arduino A0
                            |
                            +--- White wire, plug B pin 5

Arduino GND -------------------- Blue wire, plug B pin 4
```

These pins come from the 2010 shop manual and were checked on one 2010 car. A 2013 wiring diagram shows a different 40-pin plug: pin 23 white is the signal and pin 25 blue is the ground. That has not been checked on a car. For any other year, use its own wiring diagram.

### Check the fuel wires with a meter before connecting

1. With the cluster unplugged and the key off, measure ohms between pin 4 and pin 5. Expect about 14 (full) to 193 (empty).
2. Reconnect the battery, turn the key on, and measure volts from pin 5 to pin 4. It should read 0 V. If it does not, stop: it is the wrong wire.
3. Turn the key off and disconnect the battery again before wiring.

## Turn signal wires (optional)

| Signal | Cluster plug | Wire color | Arduino terminal |
| --- | --- | --- | --- |
| Left | Connector A, the door-side plug, pin 2 | Green | D3 |
| Right | Connector B, the 20-pin plug on the radio side, pin 6 (next to the white fuel wire) | Brown | D6 |

Use exactly these terminals. The program measures the voltage on them, and most of the other D terminals can't do that. Versions before December 27, 2026 used A1 and A2 here, and A3 and A6 for the headlights, so match the wiring to the program you load.

Each wire needs two resistors to bring 12 V down to about 3 V:

```
Left wire, plug A pin 2 ----[ 33k ]---+--- Arduino D3
                                      |
                                   [ 10k ]
                                      |
                                      +--- Arduino GND

Right wire, plug B pin 6 ---[ 33k ]---+--- Arduino D6
                                      |
                                   [ 10k ]
                                      |
                                      +--- Arduino GND
```

The pins are in the 2010 shop manual, and the colors come from the 2010 factory wiring diagrams. The diagrams name the two plugs the other way round, so go by the side of the car. The 2013 wiring diagram shows no turn signal wires at the cluster, because that car sends them over its data line. This method does not work at a 2013 cluster plug.

### Check the turn signals with a meter before connecting

Only probe the two pins listed. Plug A also has constant 12 V, and plug B has airbag warning light wires on pins 9 and 10.

1. With the cluster unplugged and the battery connected, put the meter's black lead on bare metal. Turn on the hazard lights. Each wire should pulse between 0 and about 12 V.
2. Turn the key on and signal left. Only the left wire should pulse. Then check the right.
3. If a wire stays at 12 V or never pulses, stop. Do not connect it.
4. Disconnect the battery and wire the resistors, with the USB cable unplugged.
5. Reconnect the battery and turn on the hazard lights. D3 and D6 should pulse to about 3 V. If either goes over 5 V, do not plug in the USB cable.

If you leave D3 and D6 empty, the program ignores them and the arrows stay off.

## Headlight wires (optional)

Both wires are in **Connector B, the 20-pin plug on the radio side**.

| Signal | Pin | Wire color | Arduino terminal |
| --- | --- | --- | --- |
| High beam | 20 | Red with black stripe | D8 |
| Lights on | 3 | Pink | D11 |

Each wire uses the same two resistors as a turn signal: 33k from the car wire to the Arduino terminal, and 10k from that terminal to GND.

There is no wire at the cluster for the low beams alone. The lights-on wire has 12 V with the parking lights or the headlights on, so the low beam symbol also lights with only the parking lights on. It can stay lit with the high beams.

These pins and colors come from the 2010 factory wiring diagrams. They have not been checked on a car, and they are only for the 2010 plug.

### Check the headlight wires with a meter before connecting

Do not touch pins 9 and 10 (airbag warning light) with the meter.

1. With the cluster unplugged, the battery connected and the key on, put the meter's black lead on bare metal.
2. Pin 3 should read 0 V with the lights off and about 12 V with the parking lights or headlights on.
3. Pin 20 should read about 12 V with the high beams on and 0 V with them off.
4. If the car has daytime running lights, check pin 20 again with the engine running and the headlights off. They share this wire, so it may show some voltage. The program counts anything above about 7.4 V as on.
5. If a wire does not read as described, do not connect it.
6. Disconnect the battery and wire the resistors, with the USB cable unplugged.
7. Reconnect the battery and turn on the lights. D8 and D11 should each read about 3 V when lit. If either goes over 5 V, do not plug in the USB cable.

If you leave D8 or D11 empty, that symbol stays off.

## Dimmer wheel wire (optional)

This reads the factory dash dimmer wheel. For now it only reports the wire's voltage. RealDash does not dim by itself from this file.

| Signal | Pin | Wire color | Arduino terminal |
| --- | --- | --- | --- |
| Dimmer wheel | Connector B, the 20-pin plug on the radio side, pin 2 (next to the pink lights-on wire) | Gray | A7 |

It uses the same two resistors: 33k from the car wire to A7, and 10k from A7 to GND.

The wheel controls the ground side of the dash lights, so the wire reads near 0 V at full bright and more as it dims. One 2010 car measured 0.05 V at full bright and about 10.4 V at full dim. The dim end can read higher with the engine running. The wire only means something with the parking lights or headlights on, so wire the lights-on wire (pin 3) as well.

### Check the dimmer wire with a meter before connecting

1. With the cluster unplugged and the parking lights on, put the meter's black lead on bare metal and the red lead on pin 2.
2. Roll the wheel from full bright to full dim. Expect about 0 V at full bright and about 10 V at full dim. If the voltage does not change, do not connect it.
3. Disconnect the battery and wire the resistors, with the USB cable unplugged.
4. Reconnect the battery, turn on the parking lights and roll the wheel again. If A7 goes over 5 V, do not plug in the USB cable.

In RealDash, **Dimmer wire volts** (under ECU Specific) shows the voltage on the car's wire. **Dimmer wire ripple** stays small if the voltage is steady and is large if the wheel pulses it. If you leave A7 empty, **Dimmer wire fitted** shows 0.

## Voltage and ohms at each fuel level

The volts are measured from **A0 to GND with the Arduino wired and powered**. They are not what the factory cluster puts on the wire.

| Fuel level | Sender ohms | Volts at A0 | Where the ohms come from |
| --- | --- | --- | --- |
| Full | 13.5 | 0.14 V | Shop manual |
| 3/4 | about 59 | 0.56 V | Calculated |
| 1/2 | 104.3 | 0.91 V | Shop manual |
| 1/4 | about 149 | 1.20 V | Calculated. One car measured 150 at about 1/4. |
| Empty | 193.4 | 1.46 V | Shop manual |

All of the volts are calculated for a 470 ohm resistor and exactly 5.00 V. A small difference is normal. The voltage goes **down** as the tank fills. About 5 V means the fuel wire is not connected.

## Load the program

Files in this folder:

- `fuel_level_realdash/fuel_level_realdash.ino`: the program for the Arduino
- `fuel_level_realdash.xml`: the file RealDash needs to understand the data

Steps:

1. Install the Arduino IDE from arduino.cc.
2. Open Tools > Board > Boards Manager, search for **Arduino megaAVR Boards**, and install it.
3. Open `fuel_level_realdash.ino`. Keep it inside its folder of the same name.
4. With nothing powered, measure ohms from 5V to A0. Near the top of the program, change `R_PULL = 470.0` to your reading.
5. Plug in the Arduino. Choose **Arduino Nano Every** under Tools > Board, and its port under Tools > Port.
6. Click Upload.

If no port appears, try another USB cable first.

## Set up RealDash

Menu names can vary a little between RealDash versions.

1. Copy `fuel_level_realdash.xml` to the screen.
2. Plug the Arduino into the screen's USB port and allow the USB device if Android asks.
3. In RealDash, go to Garage > your car > the dash > Connections > Add.
4. Choose **RealDash CAN**, then USB/Serial, and set the speed to **115200**.
5. Pick `fuel_level_realdash.xml` as the channel description file. Leave any existing engine connection as it is.
6. Set a gauge's input to **Body Electronics: Fuel Level**.
7. For the arrows, use **Body Electronics: Turn Signal Left** and **Turn Signal Right**. They switch on and off with the car's own flasher, so do not add a blink effect.
8. For the headlights, use **Body Electronics: High Beam** and **Low Beam**. Each is 0 when off and 1 when on.

If the gauge stays blank, look for a DTR option in the connection and turn it on. The Arduino only sends data when DTR is on.

## Fine-tune it

Add a RealDash text gauge for **Fuel sender ohms** (under ECU Specific). Write down the reading with a full tank and again near empty. Put those numbers in `OHM_FULL` and `OHM_EMPTY` near the top of the program and upload it again.

Do not trust the gauge for the last few gallons until you have done this. The level is averaged over about 5 seconds so fuel slosh does not make it jump. After a big change, such as a fill-up with the key on, it takes about 11 seconds to get most of the way there. It starts at the real level at power-up. To make it slower and steadier, make `SMOOTH` smaller.

If the fuel wire comes loose, the gauge holds the last good level and the ohms gauge reads 6500. **Fuel wire fault** (under ECU Specific) shows 1 for a loose wire and 2 for a wire shorted to ground. If the wire is already loose at power-up, the gauge shows 0%.

## Mounting

Insulate the underside of the board so nothing touches metal. Zip-tie the wires so they cannot pull out, and keep everything away from heater ducts and moving parts.

# Fuel level on a RealDash screen with an Arduino (2010 Hyundai Genesis Coupe)

A small Arduino reads the factory fuel sender and sends the fuel level to a RealDash screen over USB. It does not touch the engine computer. It is meant for a car where the factory gauge cluster is being removed.

The same guide with a wiring diagram, plus notes for other dashes, is at [gencoupeswaps.com](https://gencoupeswaps.com/guides/fuel-system#fuel-level).

**Status:** an earlier version of this program has run on a real Arduino Nano Every and sent correct data over USB. This version has a slower slosh filter. It was checked in a computer simulation, but it has not been compiled for the Nano Every or loaded onto a board yet. The plug, wire colors and quarter-tank reading were checked on a 2010 car. The full setup, driving with RealDash showing the level, has not been confirmed yet.

## What to buy

| Part | Notes |
| --- | --- |
| Arduino Nano Every **with headers** (ABX00033) | Pins come already fitted. ABX00028 is the same board without pins, so you would solder them on. |
| Arduino Nano Screw Terminal Adapter (ASX00037) | The Nano plugs in and the car wires go under screws. |
| 470 ohm resistor, 1/4 watt, 1% | One needed. |
| Micro-USB **data** cable | Goes from the Arduino to the screen. Charge-only cables will not work. |
| Wire, heat-shrink, zip ties, foam tape | For the two car wires and mounting. |

You also need a multimeter, a computer for loading the program, and an Android screen with RealDash and a free USB port.

## Before you start

- **The factory cluster must stay unplugged.** It cannot share the fuel wire with the Arduino.
- Unplugging it also removes the odometer and the airbag, ABS, brake and other warning lights. On a car still using the factory engine computer, check that the car runs without the cluster first.
- Turn the key off and disconnect the battery negative before unplugging the cluster or joining wires.
- Never connect 12 V to the Arduino's A0 or 5V terminal.

## Which wires to connect

Behind the gauge cluster are two plugs. Use **Connector B, the 20-pin plug on the radio side** (behind the tachometer). The other plug, on the door side, has 18 pins and is not used.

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

### Check with a meter before connecting

1. With the cluster unplugged and the key off, measure ohms between pin 4 and pin 5. Expect about 14 (full) to 193 (empty).
2. Reconnect the battery, turn the key on, and measure volts from pin 5 to pin 4. It should read 0 V. If it does not, stop: it is the wrong wire.
3. Turn the key off and disconnect the battery again before wiring.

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

If the gauge stays blank, look for a DTR option in the connection and turn it on. The Arduino only sends data when DTR is on.

## Fine-tune it

Add a RealDash text gauge for **Fuel sender ohms** (under ECU Specific). Write down the reading with a full tank and again near empty. Put those numbers in `OHM_FULL` and `OHM_EMPTY` near the top of the program and upload it again.

Do not trust the gauge for the last few gallons until you have done this. The level is averaged over about 5 seconds so fuel slosh does not make it jump. After a big change, such as a fill-up with the key on, it takes about 11 seconds to get most of the way there. It starts at the real level at power-up. To make it slower and steadier, make `SMOOTH` smaller.

If the fuel wire comes loose, the gauge drops to 0% and the ohms gauge reads 6500.

## Mounting

Insulate the underside of the board so nothing touches metal. Zip-tie the wires so they cannot pull out, and keep everything away from heater ducts and moving parts.

# Wiring board (your own circuit board)

One board of 99 × 99 mm that replaces the breadboard. The ESP32 and the TCA9548A board plug in. Every motor, sensor and probe gets its own plug.

![The wiring board in 3D](Wiring_Board_3D.jpg)

**Not built yet.** KiCad 10 reports 0 errors for the schematic and for the board. A program compared every connection with the breadboard plan and with the pins in the firmware: they are the same. Get the breadboard version working first, step by step on the [wiring page](https://srisanjai01.github.io/Bare_board_Tester_V2/#wiring). Then you know that your parts are good.

## Files

| File | What it is for |
|---|---|
| [Wiring_Board_Gerber.zip](Wiring_Board_Gerber.zip) | Upload this to a board maker |
| [Etch_at_home_1to1.pdf](Etch_at_home_1to1.pdf) | Solder side in real size, to make the board in the lab |
| [Parts_Plan.pdf](Parts_Plan.pdf) | Where each part goes |
| [Schematic.pdf](Schematic.pdf) | All connections |
| [Parts_List.csv](Parts_List.csv) | What to buy |
| [Wiring_Board_KiCad.zip](Wiring_Board_KiCad.zip) | The project for KiCad 10 |

## Measure this before you order

ESP32 and TCA9548A boards from different shops are not all the same.

1. ESP32, distance between its two pin rows (middle to middle): the board takes **25.4 mm** and **22.9 mm**. Any other distance does not fit.
2. ESP32, with USB at the bottom and the chip up: the left row must read EN, VP, VN, D34 … VIN and the right row D23, D22, TX0 … 3V3.
3. TCA9548A board: 12 pins in each row, rows **17.8 mm** or **15.2 mm** apart, VIN at the lower left.
4. Compare the order of the names at each plug with your sensors before you make the cables.

## Order it

2 layers, 99.06 × 99.06 mm, 1.6 mm thick. 2 oz copper is better for the motor current, 1 oz works.

## Or make it in the lab

1. Print `Etch_at_home_1to1.pdf` at 100 % and measure the frame: it must be 99 mm wide. The sheet shows the solder side as seen through the board from the parts side.
2. Only the solder side has copper. Drill 0.9 mm for the resistors and wires, 1.0 mm for the pin rows and sockets, 1.4 mm for the screw terminal, 1.6 mm for the diode, 3.2 mm for the corners.
3. Solder four bare wires on the parts side: W1, W2, W3 and W4. (An ordered board already has them.)
4. Put extra solder on the wide +5 V and GND copper: it carries the motor current.

## Solder in this order

1. Resistors R1 to R6. Leave RN1 empty.
2. Diode D1: the stripe goes to the square hole.
3. Sockets for the ESP32 and the TCA9548A board. Each has a second row of holes: use the row that fits your board.
4. Pin rows J1 to J18, then C1 (long leg to the +) and the screw terminal J19.
5. Multimeter on beep: +5V to GND at J19 must not beep. Only then plug in the two boards.

## Plugs

| Plug | Goes to | Pins |
|---|---|---|
| J1 | Left arm, front motor | S, +, − |
| J2 | Left arm, back motor | S, +, − |
| J3 | Right arm, back motor | S, +, − |
| J4 | Right arm, front motor | S, +, − |
| J5 | Left probe lift | S, +, − |
| J6 | Right probe lift | S, +, − |
| J7 | Clamp, left pad | S, +, − |
| J8 | Clamp, right pad | S, +, − |
| J9 | Clamp, front pad | S, +, − |
| J10 | Clamp, back pad | S, +, − |
| J11 | Angle sensor 0, left arm, front crank | GND, 5V, SDA, SCL |
| J12 | Angle sensor 1, left arm, back crank | GND, 5V, SDA, SCL |
| J13 | Angle sensor 2, right arm, back crank | GND, 5V, SDA, SCL |
| J14 | Angle sensor 3, right arm, front crank | GND, 5V, SDA, SCL |
| J15 | Left touch sensor | GND, LED+, OUT |
| J16 | Right touch sensor | GND, LED+, OUT |
| J17 | Left probe | both pins are the same |
| J18 | Right probe | both pins are the same |
| J19 | Motor supply | +5 V, GND |

The board lies beside the machine on four M3 spacers. The ESP32 moves out of its printed holder onto it. Use servo extension leads where a motor cable is too short. The motors never take their power from the ESP32: 5 V, about 10 A, comes in at J19.

RN1 is only for the case that an angle sensor does not answer: then fit a resistor network 8 × 4.7 kohm (9 pins).

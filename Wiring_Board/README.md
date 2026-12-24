# Wiring board (your own circuit board)

One board of 99 × 99 mm that replaces the breadboard. The ESP32 and the TCA9548A board plug in. Every motor, sensor and probe gets its own plug. It has **one copper layer** with wide tracks, so a college lab can make it. GND has no tracks: one copper area fills the space between the tracks and joins all GND pins.

![The wiring board in 3D](Wiring_Board_3D.jpg)

**Not built yet.** KiCad 10 reports 0 errors for the schematic and for the board. A second program read the finished copper file and looked which holes are really joined: exactly the connections of the schematic. They are the same as in the breadboard plan and in the firmware. Get the breadboard version working first, step by step on the [wiring page](https://srisanjai01.github.io/Bare_board_Tester_V2/#wiring). Then you know that your parts are good.

## Files

| File | What it is for |
|---|---|
| [Copper_1to1.pdf](Copper_1to1.pdf) | Copper side in real size, to make the board in the lab |
| [Copper_1to1_mirrored.pdf](Copper_1to1_mirrored.pdf) | The same sheet, mirrored |
| [Parts_Plan.pdf](Parts_Plan.pdf) | Where each part goes |
| [Schematic.pdf](Schematic.pdf) | All connections |
| [Parts_List.csv](Parts_List.csv) | What to buy |
| [Wiring_Board_Gerber.zip](Wiring_Board_Gerber.zip) | For a milling machine or a board maker |
| [Wiring_Board_KiCad.zip](Wiring_Board_KiCad.zip) | The project for KiCad 10 |

**If you change something in KiCad**, fill the copper areas again afterwards (key `B`), because the area is the only GND connection. Then run the rule check.

## Measure this before you make it

ESP32 and TCA9548A boards from different shops are not all the same.

1. ESP32, distance between its two pin rows (middle to middle): the board takes **25.4 mm** and **22.9 mm**. Any other distance does not fit.
2. ESP32, with USB at the bottom and the chip up: the left row must read EN, VP, VN, D34 … VIN and the right row D23, D22, TX0 … 3V3.
3. TCA9548A board: 12 pins in each row, rows **17.8 mm** or **15.2 mm** apart, VIN at the lower left.
4. Compare the order of the names at each plug with your sensors before you make the cables.

## Make it in the lab

![The finished copper side](Wiring_Board_copper.png)

1. Take a one-sided copper board, 100 × 100 mm, 1.6 mm thick.
2. Print the sheet at 100 % and measure the frame: it must be 99 mm wide. Black is the copper that stays.
3. Which sheet? If the printed side lies on the copper (toner transfer, or film with the print down): `Copper_1to1.pdf`. If the print faces up: `Copper_1to1_mirrored.pdf`. The finished copper must look like the picture above, with the words BARE BOARD TESTER V2 readable.
4. Every track is at least 1 mm wide, every gap at least 0.6 mm.
5. Drill 1.0 mm for all pins, 1.5 mm for D1 and J19, 3.2 mm for the four corners.
6. Put extra solder on the +5 V area and on the GND copper around J19, D1 and C1: they carry the motor current.

**Milling machine or board maker:** use the Gerber zip. 1 layer, copper on the bottom side, 99.06 × 99.06 mm, 1.6 mm thick. 2 oz copper is better for the motor current, 1 oz works.

## Solder in this order

A board from the lab has no names on it. Tip: print `Parts_Plan.pdf` at 100 % and glue it on the side without copper before you drill. All parts sit on that side.

1. The only wire bridge, W1: a bare wire between two holes that are 5 mm apart. It lies flat under the ESP32.
2. Resistors R1 to R6. Leave RN1 empty.
3. Diode D1: the stripe points away from the edge of the board.
4. Sockets for the ESP32 and the TCA9548A board. Each has a second row of holes: use the row that fits your board.
5. Pin rows J1 to J18, then C1 (long leg away from the edge of the board) and the screw terminal J19.
6. Multimeter on beep: +5V to GND at J19 must not beep. A very short beep while C1 charges is fine. Only then plug in the two boards.

## Plugs

| Plug | Goes to | Pins | On the ESP32 |
|---|---|---|---|
| J1 | Left arm, front motor | S, +, − | RX2 (16) |
| J2 | Left arm, back motor | S, +, − | TX2 (17) |
| J3 | Right arm, back motor | S, +, − | D18 |
| J4 | Right arm, front motor | S, +, − | D19 |
| J5 | Left probe lift | S, +, − | D21 |
| J6 | Right probe lift | S, +, − | D22 |
| J7 | Clamp, left pad | S, +, − | D25 |
| J8 | Clamp, right pad | S, +, − | D26 |
| J9 | Clamp, front pad | S, +, − | D27 |
| J10 | Clamp, back pad | S, +, − | D13 |
| J11 | Angle sensor 0, left arm, front crank | GND, 5V, SDA, SCL | TCA9548A, channel 0 |
| J12 | Angle sensor 1, left arm, back crank | GND, 5V, SDA, SCL | TCA9548A, channel 1 |
| J13 | Angle sensor 2, right arm, back crank | GND, 5V, SDA, SCL | TCA9548A, channel 2 |
| J14 | Angle sensor 3, right arm, front crank | GND, 5V, SDA, SCL | TCA9548A, channel 3 |
| J15 | Left touch sensor | GND, LED+, OUT | D34 |
| J16 | Right touch sensor | GND, LED+, OUT | D35 |
| J17 | Left probe | both pins are the same | D32, through R1 |
| J18 | Right probe | both pins are the same | D33, through R2 |
| J19 | Motor supply | +5 V, GND | not connected to the ESP32's 5 V |

At every motor plug the − pin is the one next to the edge of the board.

The board lies beside the machine on four M3 spacers. The ESP32 moves out of its printed holder onto it. Use servo extension leads where a motor cable is too short. The motors never take their power from the ESP32: 5 V, about 10 A, comes in at J19.

RN1 is only for the case that an angle sensor does not answer: then fit a resistor network 8 × 4.7 kohm (9 pins).

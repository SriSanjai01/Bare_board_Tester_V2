# Bare Board Tester V2

A bigger, fully 3D-printed version of our Auto-Clamp Dual Flying-Probe PCB Tester, for bare boards from **60 x 60 to 160 x 160 mm**: square, rectangular or round.
Designed by **Sri Sanjai A** (ECE, Bannari Amman Institute of Technology). The first version was built by team Voltforge4 for Hardware Hackathon 4.0: [main project](https://github.com/SriSanjai01/Hardware_Hackathon4.0_Automated_PCB_Tester).

> **Status: design.** The parts are checked in CAD and the firmware ran in a simulation. Nothing has been printed or tested on real hardware yet.

**Website:** https://srisanjai01.github.io/Bare_board_Tester_V2/ : the 3D model, the dashboard (with a demo) and a page that flashes the firmware over USB.

![V2 model](Images/preview.png)

**Build and verification pack** (parts with MPNs, every printed part, wiring schematics, ESP32 pinout, firmware): [PDF](Docs/V2_Build_Pack.pdf) · [Word](Docs/V2_Build_Pack.docx)

- The board is split by a 45 degree line through its middle. One probe tests each half.
- Four flat pads, each on its own small motor, push the board to the exact middle, whatever its shape. Two pad sizes for each direction: 60 to 99 mm and 100 to 160 mm.
- The fixed parts join with grooves and printed pins. Bolts and nuts only at the 4 elbows and 2 wrists.
- **Position sensing.** A magnetic angle sensor (AS5600) on every arm crank reads where each arm really is, after the gears and the horn. Every move is watched and every landing is corrected until the tip is within 0.25 mm of the target. A blocked arm or a slipped horn stops the arms within a few degrees, and the arms start where they stand at power-up, with no parking by hand. A touch sensor on each probe checks that the needle really landed, and at the right height. Before each test the probes feel the board edges, so the firmware knows where the board lies and how big it is.
- The dashboard reads the KiCad layout and follows its routed copper. A coordinate file (IPC-D-356 or position file) double-checks every pad. The ESP32 probes pair after pair, and opens and shorts show up live.

## 1. Print

38 files, 106 pieces, about 1.7 to 2.7 kg of filament. PLA or PETG, 0.2 mm layers, 4 walls, 30 to 40 % infill. Every file is already the right way up, in millimetres. Largest piece: 210 mm.

**Print one each of these first to test the fit:** `deck_with_slot`, `side_wall_front`, `drive_bracket_A`, `wedge`, `motor_staple`, `pin_staple`, `slider`, `head_frame`. Measure the MG995 horn before you print the cranks, and your ESP32 board before you print its tray.

| File | Pieces | Size (mm) | Note |
|---|---|---|---|
| [`deck_with_slot`](3D_Print_STL/deck_with_slot_x2.stl) | 2 | 150 x 150 x 32 | upside down |
| [`deck_plain`](3D_Print_STL/deck_plain_x2.stl) | 2 | 158 x 158 x 32 | upside down |
| [`side_wall_front`](3D_Print_STL/side_wall_front_x2.stl) | 2 | 19 x 150 x 70 | upside down, use a brim |
| [`side_wall_back`](3D_Print_STL/side_wall_back_x2.stl) | 2 | 19 x 155 x 70 | upside down, use a brim |
| [`end_wall_short`](3D_Print_STL/end_wall_short_x2.stl) | 2 | 85 x 18 x 70 | upside down, use a brim |
| [`end_wall_long`](3D_Print_STL/end_wall_long_x2.stl) | 2 | 210 x 18 x 70 | upside down, use a brim |
| [`wedge`](3D_Print_STL/wedge_x12.stl) | 12 | 10 x 38 x 20 |  |
| [`drive_bracket_A`](3D_Print_STL/drive_bracket_A_x2.stl) | 2 | 149 x 68 x 86 |  |
| [`drive_bracket_B`](3D_Print_STL/drive_bracket_B_x2.stl) | 2 | 149 x 68 x 86 |  |
| [`shoulder_bridge`](3D_Print_STL/shoulder_bridge_x4.stl) | 4 | 63 x 83 x 36 | the angle sensor board sits in the pocket on top |
| [`steering_crank`](3D_Print_STL/steering_crank_x2.stl) | 2 | 148 x 30 x 39 |  |
| [`second_crank`](3D_Print_STL/second_crank_x2.stl) | 2 | 148 x 30 x 39 |  |
| [`steering_follower`](3D_Print_STL/steering_follower_x2.stl) | 2 | 140 x 140 x 22 |  |
| [`second_follower`](3D_Print_STL/second_follower_x2.stl) | 2 | 164 x 164 x 21 |  |
| [`head_frame`](3D_Print_STL/head_frame_x2.stl) | 2 | 104 x 27 x 46 |  |
| [`wrist_cap`](3D_Print_STL/wrist_cap_x2.stl) | 2 | 71 x 20 x 8 |  |
| [`slider`](3D_Print_STL/slider_x2.stl) | 2 | 24 x 16 x 63 | standing, use a brim; holds the touch sensor |
| [`lift_pinion`](3D_Print_STL/lift_pinion_x2.stl) | 2 | 18 x 18 x 11 |  |
| [`clamp_rack`](3D_Print_STL/clamp_rack_x2.stl) | 2 | 67 x 16 x 19 |  |
| [`clamp_rack_mirror`](3D_Print_STL/clamp_rack_mirror_x2.stl) | 2 | 67 x 16 x 19 |  |
| [`clamp_pinion`](3D_Print_STL/clamp_pinion_x4.stl) | 4 | 42 x 42 x 6 |  |
| [`clamp_servo_plate`](3D_Print_STL/clamp_servo_plate_x4.stl) | 4 | 54 x 30 x 6 |  |
| [`pad_large_100-160mm`](3D_Print_STL/pad_large_100-160mm_x2.stl) | 2 | 32 x 26 x 11 |  |
| [`pad_large_mirror_100-160mm`](3D_Print_STL/pad_large_mirror_100-160mm_x2.stl) | 2 | 32 x 26 x 11 |  |
| [`pad_small_60-100mm`](3D_Print_STL/pad_small_60-100mm_x2.stl) | 2 | 52 x 26 x 11 |  |
| [`pad_small_mirror_60-100mm`](3D_Print_STL/pad_small_mirror_60-100mm_x2.stl) | 2 | 52 x 26 x 11 |  |
| [`pin_pad`](3D_Print_STL/pin_pad_x4.stl) | 4 | 8 x 8 x 10 |  |
| [`pin_clamp_plate`](3D_Print_STL/pin_clamp_plate_x4.stl) | 4 | 7 x 7 x 17 |  |
| [`motor_staple`](3D_Print_STL/motor_staple_x8.stl) | 8 | 30 x 18 x 8 |  |
| [`pin_staple`](3D_Print_STL/pin_staple_x8.stl) | 8 | 6 x 7 x 33 | standing, use a brim |
| [`pin_bridge`](3D_Print_STL/pin_bridge_x4.stl) | 4 | 8 x 8 x 18 |  |
| [`esp32_tray`](3D_Print_STL/esp32_tray_x1.stl) | 1 | 60 x 24 x 32 |  |
| [`esp32_clip`](3D_Print_STL/esp32_clip_x1.stl) | 1 | 60 x 16 x 11 |  |
| [`pin_esp32`](3D_Print_STL/pin_esp32_x1.stl) | 1 | 7 x 7 x 17 |  |
| [`pin_head`](3D_Print_STL/pin_head_x2.stl) | 2 | 8 x 8 x 36 | standing, use a brim |
| [`name_plate`](3D_Print_STL/name_plate_x1.stl) | 1 | 136 x 10 x 73 | standing, use a brim |
| [`probe_collar`](3D_Print_STL/probe_collar_x2.stl) | 2 | 5 x 5 x 1.5 | glued on the probe holder |
| [`probe_flag`](3D_Print_STL/probe_flag_x2.stl) | 2 | 2.6 x 2.6 x 3 | glued on the top of the probe holder |

## 2. Buy

| Part | Count |
|---|---|
| MG995 servo with horn | 4 |
| MG90S servo with horn | 6 |
| Bearing 608ZZ (8 x 22 x 7) | 12 |
| Bearing 625ZZ (5 x 16 x 5) | 4 |
| Bolt M8 x 45 with nut | 4 |
| Bolt M5 x 40 with nut | 2 |
| P75 spring probe with R75 holder | 2 |
| ESP32 DevKit V1, 30 pins | 1 |
| 5 V supply for the motors, about 10 A (estimate) | 1 |
| Capacitor 1000 uF, 10 V or more | 1 |
| Resistor 1 kohm | 2 |
| AS5600 magnetic encoder module, the common white 23 x 23 mm board with corner holes 17 mm apart (pins VCC OUT GND / DIR SCL SDA GPO), with its 6 x 2.5 mm diametric magnet. Measure yours before printing the bridges | 4 |
| TCA9548A I2C multiplexer board (the four AS5600 share one address) | 1 |
| ITR9608 slot sensor (5 mm slot) | 2 |
| Small compression spring, about 3 mm across and 6 mm long (from a pen) | 2 |
| Resistor 10 kohm (touch sensor pull-up) and 100 ohm (its LED, about 20 mA) | 2 each |

## 3. Wire

| Part | Pin |
|---|---|
| Left arm: front motor, back motor | GPIO16, GPIO17 |
| Right arm: back motor, front motor | GPIO18, GPIO19 |
| Probe up/down: left, right | GPIO21, GPIO22 |
| Clamp pads: left, right, front, back | GPIO25, GPIO26, GPIO27, GPIO13 |
| Probe wires, each through 1 kohm: left, right | GPIO32, GPIO33 |
| I2C to the TCA9548A: SDA, SCL (TCA9548A VIN to 3V3) | GPIO23, GPIO4 |
| Angle sensors on the TCA9548A channels 0, 1, 2, 3 (SDx to SDA, SCx to SCL) | left front, left back, right back, right front crank |
| Angle sensor power: VCC to 5 V, GND to GND, DIR to GND, OUT and GPO free | ESP32 VIN pin (5 V from USB) |
| Touch sensors (output, 10 kohm to 3.3 V): left, right | GPIO34, GPIO35 |

| Angle sensor over each crank | Touch sensor over each needle |
|---|---|
| ![Angle sensor](Images/sensor_angle.png) | ![Touch sensor](Images/sensor_touch.png) |

The touch sensor reads HIGH when the beam is blocked, i.e. when the needle has landed. A cut wire or a dead sensor also reads HIGH while the probe is up, and the firmware stops before it trusts it. The touch sensors run from the ESP32's 3.3 V. The white AS5600 modules are 5 V boards: power them from the ESP32's VIN pin; the TCA9548A (on 3.3 V) passes the signals between the 5 V sensor side and the 3.3 V ESP32 side. Every wire, pin by pin, is in the build pack (section 3).

![Where the angle sensors are](Images/AS5600_location.png) The existing motor pins are unchanged.

Power the motors from the 5 V supply, never from the ESP32. Join both GNDs. Put the capacitor across the motor supply.

## 4. Assemble

![Base in four steps](Images/base_steps.png)

The base is put together upside down: join the 4 decks with their puzzle tabs, push the 8 walls in one by one until they stop (they also lock into each other with puzzle joints at the corners and in the middle of each side), then push a wedge behind each wall, thick end out, until it is tight. All 12 wedges are the same part. The full order is in [`CAD/Model_Source/NOTES.md`](CAD/Model_Source/NOTES.md). The complete machine is [`CAD/Flying_Probe_Tester_V2.step`](CAD/Flying_Probe_Tester_V2.step).

![Motor bracket in three steps](Images/bracket_steps.png)

![Four pads centre any shape](Images/clamp_shapes.png)

The clamp has four flat pads, one on each side of the board, each driven by its own MG90S through a rack and pinion. The front and back pads close first, then the side pads, so the board always ends up in the middle. Each slot quarter of the deck has two drives: the left-right slot takes `clamp_rack` and a normal pad, the front-back slot takes `clamp_rack_mirror` and a mirror pad. The servo plate is the same part for both, turned over for the front-back drive. A small lip on each pad holds the board down.

The four motor brackets slide down into grooves. A wedge behind each one takes out the play, and their legs stand on the table. The pins are slightly tapered: push them in until they are tight. Trim the small motor horns to 10 mm (probe lift) and 18 mm (clamp).

| Motor held by staples | ESP32 holder |
|---|---|
| ![Motor staples](Images/preview_motor_staples.png) | ![ESP32 holder](Images/preview_esp32_holder.png) |

![Name plate](Images/preview_name_plate.png)

The name plate slides into two grooves on the front wall. Paint the raised letters so they stand out.

## 5. Upload the code

**Easiest, no Arduino IDE:** plug the ESP32 in by USB, open the website's **Flash & test** tab in Chrome or Edge on a computer and press **Install the V2 firmware**. Then the **Dashboard** tab runs the tester over the same USB cable: press **Connect by USB**. No Wi-Fi needed.

Over USB the firmware takes one command per line (`<id> /status`, `<id> /results <from>`, `<id> /cmd <json>`) and answers `@<id> <code> <json>`.

**With the Arduino IDE:**

Open [`Firmware/v2_tester/v2_tester.ino`](Firmware/v2_tester/v2_tester.ino) in the Arduino IDE. Keep all files of that folder together. You need the **esp32** board package and the **ArduinoJson** library (version 7).

```
UPLOAD
1. Open v2_tester\v2_tester.ino in the Arduino IDE.
2. Tools > Board > esp32 > DOIT ESP32 DEVKIT V1. Choose the port.
3. Upload. If it waits at "Connecting...", hold the BOOT button on the board.
4. Close the Arduino IDE (it holds the USB port). Keep the ESP32 plugged in.
5. Open https://srisanjai01.github.io/Bare_board_Tester_V2/#dashboard in Chrome or Edge
   and press "Connect by USB".

FIRST SET-UP (the page leads you through it)
1. Fit the parts: centre one motor at a time, then push its part on.
2. Clamp: type the width and depth of the board, Open, then hold Close until all four pads touch.
3. Probe heights, with a board in the clamp: save Up, then Down (the needle pushed up about 1.5 mm),
   then Measure touch for both probes.
4. Arms, the first time only: by hand, put each tip above its cross 1. Then switch on.
5. Calibrate: 5 crosses for each arm, with the printed cross sheet. This also calibrates the angle sensors.
   Clamp trims: open for 100 mm and measure the pads, then open for 160 mm and measure again.
6. Board files: choose the layout (.kicad_pcb) and, if you have it, the coordinate file. Then Live test > Start test.
The set-up stays saved when the power is off.

EVERY TIME YOU SWITCH ON
Nothing to do: the angle sensors know where the arms are and each motor starts where its arm stands.
If the page says a crank "jumped" when its motor started, its horn has slipped on the motor shaft:
tighten the horn screw, then press Relearn (the crosses stay).

SAFETY
Motors off cuts the signal to all motors. Stop raises the probes and stops.
A blocked arm, a slipped horn, a probe that sticks, a sensor that does not answer: the arms stop and switch off,
and the page says which part and what to check.
Keep the motor supply switch in reach. Keep fingers away from the arms and gears.
Try it the first time without a board and with the probes taken out.

THE TWO FILES (export both from the same KiCad board)
Layout file, .kicad_pcb (required): the pads, the board outline and the routing.
Coordinate file (optional), one of:
  IPC-D-356 test netlist (.d356): KiCad > File > Fabrication Outputs > IPC-D-356 Netlist File. Has every pad.
  Position file (.pos or .csv): KiCad > File > Fabrication Outputs > Component Placement. Has every part.
The page compares every pad (or part) of the coordinate file with the layout. If any is more than 0.05 mm
away, missing or turned, the board is NOT loaded: the files are from different versions of the board.

HOW THE TEST WORKS
1. The page reads the board size from the outline. Type it in the clamp step: the four pads centre the board.
2. It follows the copper that is really routed: tracks, arcs, vias, filled zones and copper drawn in footprints.
   Pads joined by copper must be connected, all other pads must be apart.
   It warns about nets that are not fully routed and about copper that joins two nets (a closed solder jumper,
   a net tie, a short in the layout). "What should connect: Net names only" uses the KiCad net names instead.
3. The x and y of every pad go to the ESP32. First each probe feels two board edges, away from the clamp lips:
   the firmware then knows where the board really lies (every pad is moved by that much) and that it has the
   loaded size. Edges beyond the probes' reach (boards wider than about 144 mm) rely on the clamp trims.
   Then it moves the two probes there pair after pair (plan.h):
  should be connected, is not  = OPEN
  should be apart, touches     = SHORT
4. The Live test page shows the pair being probed on the board map, the counts, the time left and every fault.
   Results: filter, search and Export CSV.
"All nets" tests every two nets. "Only nets closer than 10 mm" is faster but does not test the other nets for shorts.
One test takes about 4 to 5 seconds. The example board (40 pads, 21 copper groups) gives 178 tests, about 13 minutes.
Pads that cannot be reached like this: turn the board a quarter turn to the left, choose that position, test again.
demo_100x100.kicad_pcb with demo_100x100.d356 and demo_100x100-pos.csv are example files to try the page with.
The example has 6 nets left partly unrouted on purpose, so the routing warning shows.

LIMITS
Boards 60 to 160 mm each way, at most 400 pads and 1500 tests. One side of the board at a time.
The outer 5 mm of a 160 mm board cannot be reached.
The two pads of a test must be on different sides of the 45 degree line, at least 22 mm apart (40 mm close to that line).
The page says how many tests are not possible. Check those with a multimeter.
In the simulation (realistic servo errors, sensor noise and magnet errors) the needle landed within 0.6 mm of the pad
centre. That is a simulation: the real accuracy is not measured yet. Start with pads of 1.5 mm or more.
```

### The dashboard

**[Open the dashboard on the website](https://srisanjai01.github.io/Bare_board_Tester_V2/#dashboard)**: press **Try the demo**, then **Start test** (an example board is loaded for you), to try it without the tester. With the tester plugged in by USB, press **Connect by USB** (Chrome or Edge on a computer). Dark and light theme. The red EMERGENCY STOP (or the Esc key) stops every motor.

| Live test | Board files | Results |
|---|---|---|
| ![Live test](Images/dashboard_live.jpg) | ![Board files](Images/dashboard_files.jpg) | ![Results](Images/dashboard_results.jpg) |

These pictures are from the simulation, with an open and a short hidden in the example board: the dashboard found exactly those two.

[Cross sheet for the calibration](Firmware/cross_sheet.pdf) (print at 100 %) · [Example board](Firmware/demo_100x100.kicad_pcb) with its [test netlist](Firmware/demo_100x100.d356) and [position file](Firmware/demo_100x100-pos.csv)

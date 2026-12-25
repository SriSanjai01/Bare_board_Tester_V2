Bare Board Tester V2 – Automated PCB Testing Machine

Bare Board Tester V2 is an ESP32-based automated bare PCB testing machine designed to detect open circuits and short circuits on unpopulated printed circuit boards (PCBs).

The project uses a dual flying-probe mechanism, servo-controlled positioning, automated electrical continuity testing, and a web-based dashboard to analyse PCB connections.

Designed by Sri Sanjai A, Electronics and Communication Engineering, Bannari Amman Institute of Technology (BIT), Tamil Nadu, India.

Technologies: ESP32, PCB Testing, Flying Probe Testing, Altium Designer, KiCad, 3D CAD, Servo Motors, Embedded Systems.

Project status: Design and simulation. Physical fabrication and hardware validation are pending.

**Website:** https://srisanjai01.github.io/Bare_board_Tester_V2/ : the 3D model, the dashboard (with a demo), a page that flashes the firmware over USB, a page that puts the machine together in 3D and a page that shows every wire step by step.

![V2 model](Images/preview.png)

**Build and verification pack** (parts with MPNs, every printed part, wiring schematics, ESP32 pinout, firmware): [PDF](Docs/V2_Build_Pack.pdf) · [Word](Docs/V2_Build_Pack.docx)

- The board is split by a 45 degree line through its middle. One probe tests each half.
- Four flat pads, each on its own small motor, push the board to the exact middle, whatever its shape. Large pads for 100 to 160 mm, small ones for 60 to 99 mm, and [extra small ones](Extra_Small_Pads) below that, chosen for each direction.
- The fixed parts join with grooves and printed pins. Bolts and nuts only at the 4 elbows and 2 wrists.
- **Position sensing.** A magnetic angle sensor (AS5600) on every arm crank reads where each arm really is, after the gears and the horn. Every move is watched and every landing is corrected until the tip is within 0.25 mm of the target. A blocked arm or a slipped horn stops the arms within a few degrees, and the arms start where they stand at power-up, with no parking by hand. A touch sensor on each probe checks that the needle really landed, and at the right height. Before each test the probes feel the board edges, so the firmware knows where the board lies and how big it is.
- The dashboard reads the board straight from **Altium** (`.PcbDoc`) or **KiCad** (`.kicad_pcb`) and follows its routed copper. Altium's pick and place file, or KiCad's test netlist or position file, double-checks the positions. The ESP32 probes pair after pair, and opens and shorts show up live.

## 1. Print

38 files, 106 pieces, about 2.7 kg of **PLA**. **1.75 mm and 2.85 mm filament both work:** only set the right filament diameter in the slicer. 0.4 mm nozzle, 0.2 mm layers, 4 walls, 35 % infill (100 % for cranks, gears and pins), no support. Every file is already the right way up, in millimetres: do not scale. A 200 x 200 mm bed is enough, the longest piece (210 mm) goes on it diagonally.

The joints are made for printers that are up to 0.3 mm off: every joint has 0.3 mm of room on each side, and thin ridges fill that room. So the parts go together and still sit firmly. If a joint is too tight, file the ridges, not the tab.

**First print the fit test:** two small plates (about 40 g, 3 hours) in [`Fit_Test_Print`](Fit_Test_Print). They show whether the joints, bearings, motors and sensors fit on your printer, and what to change if not. Then print everything with the same settings. Measure your ESP32 board before you print its tray.

**Boards under 60 mm** need four more clamp pads: [`Extra_Small_Pads`](Extra_Small_Pads), an extra print that is not part of the 38 files. Print them only if you have such boards.

| File | Pieces | Size (mm) | Note |
|---|---|---|---|
| [`deck_with_slot`](3D_Print_STL/deck_with_slot_x2.stl) | 2 | 150 x 150 x 32 | upside down |
| [`deck_plain`](3D_Print_STL/deck_plain_x2.stl) | 2 | 158 x 158 x 32 | upside down |
| [`side_wall_front`](3D_Print_STL/side_wall_front_x2.stl) | 2 | 19 x 150 x 70 | upside down, use a brim |
| [`side_wall_back`](3D_Print_STL/side_wall_back_x2.stl) | 2 | 19 x 155 x 70 | upside down, use a brim |
| [`end_wall_short`](3D_Print_STL/end_wall_short_x2.stl) | 2 | 85 x 18 x 70 | upside down, use a brim |
| [`end_wall_long`](3D_Print_STL/end_wall_long_x2.stl) | 2 | 210 x 18 x 70 | upside down, use a brim |
| [`wedge`](3D_Print_STL/wedge_x12.stl) | 12 | 9.8 x 38 x 20 |  |
| [`drive_bracket_A`](3D_Print_STL/drive_bracket_A_x2.stl) | 2 | 149 x 68 x 86 |  |
| [`drive_bracket_B`](3D_Print_STL/drive_bracket_B_x2.stl) | 2 | 149 x 68 x 86 |  |
| [`shoulder_bridge`](3D_Print_STL/shoulder_bridge_x4.stl) | 4 | 63 x 83 x 28 | lies on its side; the angle sensor board sits in the pocket |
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
| [`pad_large_100-160mm`](3D_Print_STL/pad_large_100-160mm_x2.stl) | 2 | 32 x 26 x 12 |  |
| [`pad_large_mirror_100-160mm`](3D_Print_STL/pad_large_mirror_100-160mm_x2.stl) | 2 | 32 x 26 x 12 |  |
| [`pad_small_60-100mm`](3D_Print_STL/pad_small_60-100mm_x2.stl) | 2 | 52 x 26 x 12 |  |
| [`pad_small_mirror_60-100mm`](3D_Print_STL/pad_small_mirror_60-100mm_x2.stl) | 2 | 52 x 26 x 12 |  |
| [`pin_pad`](3D_Print_STL/pin_pad_x4.stl) | 4 | 8 x 8 x 10 |  |
| [`pin_clamp_plate`](3D_Print_STL/pin_clamp_plate_x4.stl) | 4 | 7 x 7 x 17 |  |
| [`motor_staple`](3D_Print_STL/motor_staple_x8.stl) | 8 | 30 x 19 x 8 |  |
| [`pin_staple`](3D_Print_STL/pin_staple_x8.stl) | 8 | 5.7 x 7 x 33 | standing, use a brim |
| [`pin_bridge`](3D_Print_STL/pin_bridge_x4.stl) | 4 | 8 x 8 x 18 |  |
| [`esp32_tray`](3D_Print_STL/esp32_tray_x1.stl) | 1 | 60 x 24 x 32 |  |
| [`esp32_clip`](3D_Print_STL/esp32_clip_x1.stl) | 1 | 60 x 16 x 11 |  |
| [`pin_esp32`](3D_Print_STL/pin_esp32_x1.stl) | 1 | 7 x 7 x 17 |  |
| [`pin_head`](3D_Print_STL/pin_head_x2.stl) | 2 | 8 x 8 x 36 | standing, use a brim |
| [`name_plate`](3D_Print_STL/name_plate_x1.stl) | 1 | 136 x 9.3 x 73 | standing, use a brim |
| [`probe_collar`](3D_Print_STL/probe_collar_x2.stl) | 2 | 5 x 5 x 1.5 | glued on the probe holder |
| [`probe_flag`](3D_Print_STL/probe_flag_x2.stl) | 2 | 3.6 x 3.6 x 2.7 | glued on the top of the probe holder |

## 2. Buy

| Part | Count |
|---|---|
| MG995 servo with horn | 4 |
| MG90S servo with horn | 6 |
| Bearing 608ZZ (8 x 22 x 7) | 12 |
| Bearing 625ZZ (5 x 16 x 5) | 4 |
| Bolt M8 x 45 with nut | 4 |
| Bolt M5 x 40 with nut | 2 |
| P75 spring probe with a cone head 1.3 mm wide (usually sold as P75-E2: check on the shop's picture that the head is a cone, not a cup or a crown), with R75 holder | 2 |
| ESP32 DevKit V1, 30 pins | 1 |
| 5 V supply for the motors, about 10 A (estimate) | 1 |
| Capacitor 1000 uF, 10 V or more | 1 |
| Resistor 1 kohm | 2 |
| AS5600 magnetic encoder module, the common white 23 x 23 mm board with corner holes 17 mm apart (pins VCC OUT GND / DIR SCL SDA GPO), with its 6 x 2.5 mm diametric magnet. Measure yours before printing the bridges | 4 |
| TCA9548A I2C multiplexer board (the four AS5600 share one address) | 1 |
| ITR9608 slot sensor (5 mm slot) | 2 |
| Small compression spring, 3 to 5 mm across and 6 mm long (from a pen) | 2 |
| Resistor 10 kohm (touch sensor pull-up) and 100 ohm (its LED, about 20 mA) | 2 each |
| Breadboard with 400 holes, jumper wires, two screw strips with 13 places | 1 set |

## 3. Wire

**Step by step:** the [wiring page](https://srisanjai01.github.io/Bare_board_Tester_V2/#wiring) shows all 84 wires one after the other, on a breadboard plan and in the 3D model, with boxes to tick.

![The wiring page](Images/wiring_page.jpg)

1. **First a breadboard.** The ESP32 stays in its printed holder. The motor current never runs over the breadboard: the red and brown motor wires go to two screw strips.
2. **Later your own circuit board.** [`Wiring_Board`](Wiring_Board) has the KiCad project of a board with one copper layer, so a college lab can make it, with the copper sheet in real size. GND is one copper area without tracks. The files to order it are there too. It is designed and checked by program, not built yet.

The pins, for both:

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

The touch sensor reads HIGH when the beam is blocked, i.e. when the needle has landed. A cut wire or a dead sensor also reads HIGH while the probe is up, and the firmware stops before it trusts it. The touch sensors run from the ESP32's 3.3 V. The white AS5600 modules are 5 V boards: power them from the ESP32's VIN pin; the TCA9548A (on 3.3 V) passes the signals between the 5 V sensor side and the 3.3 V ESP32 side. Every wire is also in the build pack (section 3).

![Where the angle sensors are](Images/AS5600_location.png) The existing motor pins are unchanged.

Power the motors from the 5 V supply, never from the ESP32. Join both GNDs. Put the capacitor across the motor supply.

## 4. Assemble

**Step by step in 3D:** the [assembly page](https://srisanjai01.github.io/Bare_board_Tester_V2/#assembly) shows what goes into what, in 24 steps. Push each part into its place with the mouse or a finger, look through the parts, cut a joint open, or watch the whole build. It also finds the place of a part you have in your hand.

[![The assembly page](Images/assembly_page.jpg)](https://srisanjai01.github.io/Bare_board_Tester_V2/#assembly)

All 166 parts were pushed along these ways in CAD, and none touched another. The machine itself is not built yet.

![Base in four steps](Images/base_steps.png)

The base is put together upside down: join the 4 decks with their puzzle tabs, push the 8 walls in one by one until they stop (they also lock into each other with puzzle joints at the corners and in the middle of each side), then push a wedge behind each wall, thick end out, until it is tight. All 12 wedges are the same part. The full order is in [`CAD/Model_Source/NOTES.md`](CAD/Model_Source/NOTES.md). The complete machine is [`CAD/Flying_Probe_Tester_V2.step.zip`](CAD/Flying_Probe_Tester_V2.step.zip) (unzip it first).

![Motor bracket in three steps](Images/bracket_steps.png)

![Four pads centre any shape](Images/clamp_shapes.png)

The clamp has four flat pads, one on each side of the board, each driven by its own MG90S through a rack and pinion. The front and back pads close first, then the side pads, so the board always ends up in the middle. Each slot quarter of the deck has two drives: the left-right slot takes `clamp_rack` and a normal pad, the front-back slot takes `clamp_rack_mirror` and a mirror pad. The servo plate is the same part for both, turned over for the front-back drive. A small lip on each pad holds the board down.

The four motor brackets slide down into grooves. A wedge behind each one takes out the play, and their legs stand on the table. The pins have three thin ridges: push them in until they are tight.

**Centre every motor before its crank or gear goes on.** Flash the ESP32 first (section 5). Connect this motor and the 5 V supply (its minus also to the ESP32's GND), open **Set-up** on the dashboard, choose the motor under *Fit the parts* and press **Centre this motor**. It turns to its middle and holds it: push the part on the way the page says.

Horns: trim those of the small motors to 10 mm (probe lift) and 18 mm (clamp), from tip to tip. On the MG995 horns keep one long arm and trim the others to 11 mm from the centre.

| Motor held by staples | ESP32 holder |
|---|---|
| ![Motor staples](Images/preview_motor_staples.png) | ![ESP32 holder](Images/preview_esp32_holder.png) |

![Name plate](Images/preview_name_plate.png)

The name plate slides into two grooves on the front wall. Paint the raised letters so they stand out.

## 5. Upload the code

**Easiest, no Arduino IDE:** plug the ESP32 in by USB, open the website's **Flash & test** tab in Chrome or Edge on a computer and press **Install the V2 firmware**. Then the **Dashboard** tab runs the tester over the same USB cable: press **Connect by USB**. No Wi-Fi needed.

After an update of this project, flash again: the dashboard says so when the ESP32 still has an older version. Say **No** when it asks to erase, then the saved set-up stays.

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
5. Calibrate: 5 crosses for each arm, with the printed cross sheet. From them the tester learns its angle sensors and the real sizes of your printed arms, so set each tip exactly: look along both lines of the cross, last steps 0.2 mm.
   Clamp trims: open for 100 mm and measure the pads, then open for 160 mm and measure again.
6. Board files: choose the layout (.PcbDoc from Altium or .kicad_pcb from KiCad) and, if you have it, the coordinate file. Then Live test > Start test.
The set-up stays saved when the power is off.

EVERY TIME YOU SWITCH ON
Nothing to do: the angle sensors know where the arms are and each motor starts where its arm stands.
If the page says a crank "jumped" when its motor started, its horn has slipped on the motor shaft:
tighten the horn screw, then press Relearn (the crosses stay).

SAFETY
EMERGENCY STOP, Motors off and the Esc key cut the signal to every motor at once (over Wi-Fi within about a second).
Stop (beside Start test) ends the test: the probes come up and the arms keep holding.
After a stop, an emergency stop or a power cut, press Start test again: the arms go to their corners first.
Arms found almost touching each other are not switched on. The page asks you to move them apart by hand.
A blocked arm, a slipped horn, a probe that sticks, a sensor that does not answer: the arms stop and switch off,
and the page says which part and what to check.
Keep the motor supply switch in reach. Keep fingers away from the arms and gears.
Try it the first time without a board and with the probes taken out.

THE TWO FILES (both from the same board)
From Altium:
  Layout file (required): your saved board itself, .PcbDoc. Nothing to export.
  Coordinate file (optional), the pick and place file (.csv or .txt): File > Assembly Outputs > Generates pick and
  place files. Altium saves it in the folder "Project Outputs for ..." beside the project. The normal settings work,
  in mil or mm. Has every part.
  The page says 152.4 x 101.6 mm, but your board is smaller? That is the size Altium gives every new board. Select the
  edge lines of your board, then Design > Board Shape > Define Board Shape from Selected Objects, and save.
  Ground areas without copper? Tools > Polygon Pours > Repour All, and save.
From KiCad:
  Layout file (required): .kicad_pcb. Files of KiCad 5 to 10 work.
  Coordinate file (optional), one of:
    IPC-D-356 test netlist (.d356): File > Fabrication Outputs > IPC-D-356 Netlist File. Has every pad.
    Position file (.pos or .csv): File > Fabrication Outputs > Component Placement. Has every part.
The page compares every pad (or part) of the coordinate file with the layout. If any is more than 0.05 mm
away, missing, turned or on the other side, the board is NOT loaded: the files are from different versions of the board.
"Remove" takes the coordinate file out again.

HOW THE TEST WORKS
1. The page reads the board size from the outline and fills it in at the clamp step: the four pads centre the board.
2. It follows the copper that is really routed: tracks, arcs, vias, copper areas and copper drawn in footprints.
   Pads joined by copper must be connected, all other pads must be apart.
   It warns about nets that are not fully routed and about copper that joins two nets (a closed solder jumper,
   a net tie, a short in the layout). "What should connect: Net names only" uses the net names of the layout instead.
   Left out and listed on the page: pads under solder mask, pads outside the outline or less than 0.6 mm from the
   edge, holes without copper. A pad with a hole wider than 1 mm is touched beside its hole, not in it.
3. The x and y of every pad go to the ESP32. First each probe feels two board edges, away from the clamp lips:
   the firmware then knows where the board really lies (every pad is moved by that much) and that it has the
   loaded size. Edges beyond the probes' reach (boards wider than about 144 mm) rely on the clamp trims.
   A round board is lined up by eye instead, see ROUND BOARDS.
   Then it moves the two probes there pair after pair (plan.h):
  should be connected, is not  = OPEN
  should be apart, touches     = SHORT
4. The Live test page shows the pair being probed on the board map, the counts, the time left and every fault.
   Results: filter, search and Export CSV. "What is probably wrong" names the pads and nets behind the bad tests.
   It is worked out from the measurements by fixed rules, not by an AI.
"All nets" tests every two nets. "Only nets closer than 10 mm" is faster but does not test the other nets for shorts.
Before the first test the probes feel for the edges of the board (up to 2 minutes), then one test takes 4 to 5 seconds.
The example board (40 pads, 21 copper groups) gives 184 tests, about 16 minutes in all, and 21 more after the quarter turn.
Pads that cannot be reached like this: turn the board a quarter turn to the left, choose that position, test again.
The report then holds both positions.
Example files to try the page with, the same board from both programs:
  Altium: demo_100x100.PcbDoc with "Pick Place for demo_100x100.csv"
  KiCad: demo_100x100.kicad_pcb with demo_100x100.d356 or demo_100x100-pos.csv
The example has 6 nets left partly unrouted on purpose, so the routing warning shows.

ROUND BOARDS (and others without straight sides)
The clamp puts them in the middle, but they can lie turned, and the edges do not show how much. So you line them up:
1. Put the board in as the map shows it and close the clamp.
2. Live test page, "Line up this board": send the left needle to its pad, move it with the arrows until it is
   exactly over the middle of the pad, confirm. Then the same with the right needle.
3. The page shows how the board lies. More than 5 degrees turned: open the clamp and turn it back by hand first.
Opening the clamp or switching the motors off means lining up again.

LIMITS
Boards 40 to 160 mm each way, at most 400 pads and 1500 tests. One side of the board at a time.
A long board may be narrower, down to 20 mm, if its width and depth add up to 100 mm or more. Round boards: from 51 mm across.
A side under 60 mm needs the extra small clamp pads. The Set-up page says which pads belong to the size of your board.
The clamp presses on the middle of each side and holds the board down just beside it. If a board cannot be held
there, the page says at which side, and whether it fits lying the other way.
The outer 5 mm of a 160 mm board cannot be reached.
The two pads of a test must be on different sides of the 45 degree line and far enough apart: at least 25 mm, or 35 to 58 mm
when both lie right at that line (the further from the middle of the board, the more).
So on a small board only a part of the tests is possible. The page says how many are not. Check those with a multimeter.
In the simulation (realistic servo errors, sensor noise, magnet errors, and arms from an old printer) the needle landed within
0.8 mm of the pad centre, also on boards that are lined up by eye. That is a simulation: the real accuracy is not measured yet. Start with pads of 1.6 mm or more.
```

### The dashboard

**[Open the dashboard on the website](https://srisanjai01.github.io/Bare_board_Tester_V2/#dashboard)**: press **Try the demo**, then **Start test** (an example board is loaded for you), to try it without the tester. With the tester plugged in by USB, press **Connect by USB** (Chrome or Edge on a computer). Dark and light theme. The red EMERGENCY STOP (or the Esc key) switches every motor off at once; **Stop** beside Start test only ends the test.

| Live test | Board files | Results |
|---|---|---|
| ![Live test](Images/dashboard_live.jpg) | ![Board files](Images/dashboard_files.jpg) | ![Results](Images/dashboard_results.jpg) |

These pictures are from the simulation, with an open and a short hidden in the example board: the dashboard found exactly those two.

[Cross sheet for the calibration](Firmware/cross_sheet.pdf) (print at 100 %) · Example board for Altium: [layout](Firmware/demo_100x100.PcbDoc) and [pick and place file](Firmware/Pick%20Place%20for%20demo_100x100.csv) · the same board for KiCad: [layout](Firmware/demo_100x100.kicad_pcb), [test netlist](Firmware/demo_100x100.d356) and [position file](Firmware/demo_100x100-pos.csv)

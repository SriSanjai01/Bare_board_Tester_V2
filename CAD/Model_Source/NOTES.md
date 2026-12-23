## Requirements
- New version of the 100 mm laser-cut tester: base 300 x 300 mm, all parts 3D printed (FDM). Follow .soma/skills/3d-printing.md, tolerances.md, joints.md, assemblies.md. Printers: the old ones of the college lab, PLA, 2.85 mm filament, up to 0.3 mm off (told by the user on 2026-12-23). Assumed: 0.4 mm nozzle, bed at least 200 x 200 mm. The joints must go together in spite of that error, but must not be loose.
- The plan of the machine is 3 times larger. Servos, screws and walls are not scaled: 4 MG995 and 6 MG90S (the clamp has 4 since its pads move on their own). Height follows the function.
- The board is split along the diagonal from top left to bottom right (seen from above): left probe = bottom left half, right probe = top right half.
- Safe positions (checked along the whole limit with the outlines of the arms, also with the errors of an old printer): with both tips on the diagonal at least 35 mm apart in the middle of the board, growing to 58 mm at its two ends. Away from the diagonal less, down to 24.5 mm where the two tips together are 13.5 mm away from it. At least 3 mm of air stay between the arms.
- Boards 60 to 160 mm each way: square, rectangle or round, 1.6 mm thick (assumed). Clamp pads per direction: large 100 to 160 mm, small 60 to 99 mm. The probes reach up to 5 mm from the edge of a 160 mm board.
- The user wants puzzle joints everywhere. Only 6 bolts with nuts stay: 4 elbows and 2 wrists (they turn under load), plus the small screws of the servos.
## Design
- Each arm is straight, the head points at the diagonal, the lift servo sits behind the tip on its own side.
- The rack of the probe lift is a slider inside a closed guide. It runs on eight thin rails with 0.15 mm of room, everything else has 0.35 mm (FIT, RUN). If it sticks, scrape the rails.
- Arms: 22 mm high beams, 18 mm thick cranks, two 608ZZ bearings 15 mm apart in every elbow, upper 625ZZ bearing in a bridge above every MG995.
- Every joint has 0.3 mm of room on each side (GAP), because the printers may be that much off. Small ridges, 0.2 to 0.25 mm high (RIB, RIB_P), stand on one of the two parts and fill that room, so the joint is firm: about 0.1 mm of play is left in an exact print, none in a fat one. A print that is too fat only squeezes the ridges; they can be filed off. Bearing seats: 0.4 mm larger in diameter with six ridges.
- Puzzle tabs have flanks at 60 degrees to the pull, so 0.1 mm of room moves a part only 0.12 mm. The wedges behind walls and brackets take up what is left, for prints from 0.3 mm too fat to 0.5 mm too thin.
- The outline on the print bed is cut back by 0.35 and 0.15 mm in the first two layers (elephant's foot). Ceilings with a hole (bearing seats, grooves with a lock pin, the ledge over the probe) are opened in two thin steps so they print as straight bridges. Nothing starts in mid-air: checked layer by layer at 0.2 mm.
- Gears: 0.25 mm thinner teeth, 0.15 mm shorter, gaps 0.05 mm deeper than standard.
- Joints: base quarters with puzzle tabs, six on every plain quarter, four of them with ridges. Drive brackets slide down dovetails in the base wall. Shoulder bridges, clamp servo plates, clamp pads and probe heads slide in and are held by printed lock pins.
## Print
- Decks, walls and drive brackets upside down, shoulder bridges on their side, wrist caps upside down, sliders standing with a brim, the rest as modelled. Short bridges inside pockets print without support on most printers.
- First print the fit test (fit_test.py, two small plates). Too tight or too loose: set "horizontal expansion" in the slicer, do not scale the parts.
- Run a 1.5 mm drill through the holes for the needle holder (slider, collar, flag).
## Bought parts
| Part | Count |
|---|---|
| MG995 / MG90S with horns. Their own small screws: 1 per horn, 2 per MG90S | 4 / 6 |
| 608ZZ bearing 8x22x7 (elbows 8, shoulders 4) | 12 |
| 625ZZ bearing 5x16x5 (wrists) | 4 |
| M8x45 + nut (elbows) | 4 |
| M5x40 + nut (wrists) | 2 |
| Receptacle R75-2W + P75 spring probe (assumed type) | 2 |
| AS5600 module, common white 23x23 mm board, holes 17 mm apart (MEASURE YOURS) + 6x2.5 mm diametric magnet | 4 |
| TCA9548A I2C multiplexer | 1 |
| ITR9608 slot sensor (5 mm slot) | 2 |
| Small spring 3 to 5 mm across, about 6 mm long (cut from a pen spring) | 2 |
| 10 kohm and 100 ohm resistors (touch sensors) | 2 each |

ESP32, 5 V motor supply, capacitor and the resistors of the probe wires: see the README.
## Assembly order
Before a crank or gear goes on a motor, the motor must stand in its middle. Flash the ESP32 first (README, section 5). Connect this motor: red and brown to the 5 V supply, orange to its GPIO, the supply's minus also to the ESP32's GND. On the dashboard open Set-up, choose the motor under "Fit the parts" and press "Centre this motor". It turns to its middle and holds it: push the part on the way the page says.

Every step with the real parts in 3D: https://srisanjai01.github.io/Bare_board_Tester_V2/#assembly

1. Work upside down: both slot decks face down on the table, push the puzzle tabs of the plain decks into them. Push the eight walls in from above, one after the other in any order, until they stop: they also lock into each other with puzzle joints. Then a wedge behind each wall, thick end out, until it is tight. Turn the base over.
2. Clamp racks from below into the slots (clamp_rack in the left-right slots, clamp_rack_mirror in the front-back slots). Pads slide onto the key from the middle of the machine outwards (mirror pads front and back), pad pins in.
3. Centre the four clamp servos. Each goes on its plate with its pinion (horn trimmed to 18 mm from tip to tip). Turn the plate over for the front and the back. Hold the pad where the page says, lift the plate between its rails and slide it towards the rack, plate pin in: first left and right, then front and back.
4. MG995 into the drive brackets, its shaft in line with the pocket at the outer end, a staple over each ear, staple pins under the shelf. Brackets slide down into the base until they stop (B front left and back right, A in the other two corners: the pocket for the bridge is nearer to the middle of the machine), then tap a wedge in behind each one until it is tight.
5. Glue a magnet into the top of each crank stub (any turn). Centre the four MG995. Screw each horn on (one long arm, the others trimmed to 11 mm from the centre), turned so that its crank stands as the page says. Crank down onto the horn, bearing into the bridge, bridge down onto crank and bracket, bridge pin in.
6. Angle sensors: solder 5 wires (VCC, GND, SDA, SCL, DIR) on the side without the chip, trim the tails under it to 1.5 mm, then drop the board chip-down into the pocket on top of each bridge: the four pegs go through its corner holes. A drop of hot glue on each peg, cable out through the notch.
7. Bearings into the followers. M8 bolts up through the cranks while their ends are outside the base, followers down onto the bolts, nuts on.
8. Probe: collar with the spring on top of it into the window of the slider, needle holder down through both, collar glued to it, flag glued on top. Push the ITR9608 into its pocket from above, slot down, until the flag just stays out of the beam with the probe hanging free, then glue it.
9. Centre the two lift servos. Slider into the head, about 6 mm below its top position, pinion through the window, then the MG90S (horn trimmed to 10 mm from tip to tip).
10. Hold the steering arm aside. Wrist cap into the groove on top of the steering follower, head into the groove below it, head pin in. Swing the arm in until the end of the second follower sits between head and cap, wrist bolt last.

Measure before printing: the AS5600 board size and hole spacing (SEN_W, SEN_HOLE_PITCH in params.py), the ITR9608 beam height (OPT_SLOT), the spring.
## Datasheet sizes (looked up 2026-12-20)
| Part | Size used (mm) | Source |
|---|---|---|
| MG995 | total height 42.7, length 40.9, case height 37, width 20, over the ears 54, ears at 26.8 | towerpro.com.tw/product/mg995-robot-servo-180-rotation |
| MG90S | total height 32.5, length 22.8, case height 28.4, width 12.4, over the ears 32.1, ears at 18.5 | towerpro.com.tw/product/mg90s-3 |
| 608ZZ | 8 x 22 x 7 | SKF 608-2Z |
| 625ZZ | 5 x 16 x 5 | SKF 625-2Z |
| R75-2W | 1.32 x 26.5 | seller listings, no maker drawing found |
| Screws, nuts, inserts | ISO 4762, ISO 4032, ruthex | soma.fasteners |
NOT in any datasheet found, read from drawings or usual values, measure these: ear thickness 2.5, shaft 10.2 from the case end, arm horn 6 wide and 19 long with a 9 mm hub, plate height 45.0 to 47.2; MG90S ear holes 28.2, shaft 5.9 from the case end, horn hub 7.2 and arm 5 wide, plate 5.9 to 7.1 above the case.

## Clamp
- Four flat pads, one on every side of the board, each on its own MG90S with rack and pinion (module 1, 40 teeth, 95 degrees for the whole way). Left and right move along X, front and back along Y, so any rectangle or circle ends up in the middle.
- Each pad: 6 mm ledge under the board, fence, 1.5 mm lip over the board edge (0.2 mm above a 1.6 mm board). The lip slopes 45 degrees below, so it prints without sagging and pushes the board down. Open 3 mm, the board drops in between the lips.
- The two drives of a slot quarter are mirror images (clamp_rack_mirror, mirror pads). The servo plate is symmetric in height: the same part turned over. The pad lines run 21 mm beside the axes, away from the puzzle tabs of the seams, and the pinions sit outside the way of the keys, so the two servo plates of a quarter miss each other.
- The firmware closes front and back first, then the sides, then presses 1 mm. Checked in CAD: 81 board sizes from 60 to 160 mm both ways, closed and open: centred, on 4 ledges, under 4 lips, no part touches another.

## Name plate
- 136 x 73 x 4 mm, letters raised 1 mm, right half of the front wall. Two dovetails slide down into grooves, no screws. The same grooves are in the back wall, because both long end walls are the same print.
- Text and sizes are `TITLE`, `NAMES`, `NP_TITLE` in `parts/params.py`. Capitals: title 9 mm, names 9 / 1.618 = 5.6 mm, line pitch 9 mm. The font is Arial Narrow Bold from Windows.
- Print it standing, upside down, with a brim. Paint the letters or rub a marker over them for contrast.

## ESP32 holder
- ESP32 DevKit V1 (30 pins), 51.8 x 28.5 x 1.6 mm with 0.3 mm clearance. Sizes from sellers and users, no maker drawing: measure the board. A 38-pin board needs other values for ESP_L and ESP_W in `parts/params.py`.
- On the front wall beside the cable hole. The tray slides down two dovetails, the board slides in from above (USB to the left, components to the wall, pins outwards), the clip closes it, one lock pin (14 mm) holds the clip.
- Both short end walls carry the grooves, because they are the same print; the second pair stays free.

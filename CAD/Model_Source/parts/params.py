"""Dimensions in mm. Origin: centre of the board area, Z up, table at Z = 0.
The machine is symmetric: the right half is the left half turned 180 degrees about Z."""
import math
# printing
# Made for old printers (PLA, 2.85 mm filament) that may be up to 0.3 mm off: every joint has that much room on each side, and
# small ridges on one of the two parts fill the room, so the joint is firm and not loose. Too tight: file the ridges, not the tab.
GAP = 0.3             # room per side between a printed pocket and what goes into it
ZGAP = 0.2            # the same in height, where a printer is more exact
RIB, RIB_P = 0.2, 0.25   # height of the ridges: puzzle joints / joints that hold the needle in place
FIT, RUN = 0.35, 0.2  # parts that slide while the machine works: room per side, height of the rails they run on (0.15 mm is left)
SEAM_G = 0.2          # half the slit between two neighbours in the base
BED = (220, 220, 250)
# base: the original 100 mm box times 3
BASE = 300.0; HALF = BASE / 2; DECK_T = 6.0; WALL = 5.0; DECK_Z = 76.0; FLANGE = 6.0; FLANGE_H = 12.0
# groove joints: dovetails for fixed parts, printed lock pins, no nuts
DT_N, DT_W, DT_D = 12.0, 18.0, 6.0                    # drive bracket on the base: neck, width, depth
POD_OUT = 0.11                                       # the wedge pushes the bracket this far out, until its dovetails are tight
WG_W, WG_Z0, WG_Z1, WG_T, WG_S = 20.0, 49.0, 87.0, 1.6, 1 / 12   # wedge: width, lower and upper end, thickness at the lower end, slope
WW_TOP = 60.0                                        # thin end of a wedge behind a wall. All wedges are drawn where they get tight in an exact print; they can go 8 mm further or stop 9 mm earlier
WALL_B = 0.4                                         # room between a wall or bracket and the base before its wedge is in
# side walls: puzzle tabs and one wedge each. (distance from the middle of the side, depth of the wall there)
WX_TABS, WX_WEDGE, WX_PADS = ((43.0, 11.0), (87.0, 11.0), (120.0, 5.0)), (65.0, 11.0), ((31.0, 99.0, 11.0),)                 # motor bracket sides
WE_TABS, WE_WEDGE, WE_PADS = ((82.5, 9.0), (125.5, 9.0)), (104.0, 9.0), ((71.5, 135.65, 9.0),)                              # short end wall with the ESP32
WN_TABS, WN_WEDGE, WN_PADS = ((31.0, 9.0), (125.0, 9.0)), (78.0, 9.0), ((20.0, 42.0, 9.0), (66.0, 90.0, 9.0), (114.0, 135.65, 9.0))  # long end wall with the name plate
W_SPLIT, W_OUT = 65.0, 0.11                          # joint between short and long end wall, how far the wedge pushes a wall out
WJ_N, WJ_W, WJ_D, WJ_T, WJ_PAD, WJ_Z = 5.0, 8.0, 5.0, 11.0, 17.5, 43.0   # wall to wall dovetails: neck, width, depth, their centre and the thickness of the wall there, height
WJ_C, WJ_GAP = 136.0, 0.35                           # corner joints, distance from the middle of the side; room in all wall to wall joints
LEG, LEG_Z = 8.0, 0.2                                # legs under the outer end of the drive brackets
DT_Z = 20.0                                          # bottom stop of that groove
KEY_N, KEY_W2, KEY_D, KEY_Z0 = 8.0, 14.0, 8.0, 44.0   # puzzle tabs between the base quarters
HT_N, HT_W, HT_D = 5.0, 9.0, 3.0                      # probe head on the follower
LOCK_D, LOCK_HOLE = 5.0, 5.4                         # printed lock pins
THIN_D, THIN_HOLE = 4.0, 4.4                         # thinner pins where the part is only 6 mm thick
# board
BOARD_T = 1.6; SEAT_Z = DECK_Z + 8.0; BOARD_Z = SEAT_Z + BOARD_T
# ESP32 DevKit V1, 30 pins. No maker drawing: sizes from sellers and users, measure yours
ESP_L, ESP_W, ESP_T = 51.8, 28.5, 1.6
ESP_X, ESP_Z = -104.0, 22.0                          # centre of the tray on the front wall, its underside
ED_N, ED_W, ED_D, ED_S = 8.0, 12.0, 4.0, 18.0         # its two dovetails: neck, width, depth, distance from the centre
ESP_D, ESP_B = 14.0, 26.0                            # back of the circuit board in front of the wall, its lower edge
# name plate on the right half of the front wall, golden ratio: title / names = line pitch / names = 1.618
PHI = (1 + math.sqrt(5)) / 2
NP_W, NP_T, NP_X, NP_Z0, NP_Z1 = 136.0, 4.0, 78.0, 2.0, 75.0   # width, thickness, centre, underside, top
NP_S, NP_G, NP_UP = 47.0, 20.0, 1.0                  # dovetails from the centre, bottom stop of their grooves, height of the letters
NP_TITLE = 9.0; NP_SMALL = NP_TITLE / PHI             # height of the capitals
TITLE = ("BARE", "BOARD", "TESTER")
NAMES = ("Designed by", "Sri Sanjai A (3rd yr ECE)")
# arms (found by a search over reach, angle error and clearances)
SHX, SHY = 246.0, 54.0      # shoulder shafts
L1, L2 = 120.0, 196.0        # crank, follower
NOSE = 48.0                 # wrist pivot to probe tip
PSI = 0.0                   # bend between steering follower and nose: straight
REACH = 75.0                # probes cover +-75 mm: a 160 mm board up to 5 mm from its edge
# heights
TIP_UP = 10.0               # tip above the board when raised
LIFT = 12.0                 # 10 mm down to the board + 2 mm spring stroke
HEAD_Z = BOARD_Z + TIP_UP + 23; HB = HEAD_Z - 8   # underside of the probe head, its reference height
PLATE_T = 5.5; BEAM_Z = HEAD_Z + PLATE_T; BEAM_H = 22.0; BEAM_W = 14.0   # tall beams against sagging
CRANK_T = 18.0; Z0 = BEAM_Z - 1.5 - CRANK_T       # underside of the cranks, thick against twisting
TOP_BRG = Z0 + 32.0                               # upper shoulder bearing, high above the servo
CAP_Z = BEAM_Z + BEAM_H; CAP_T = 5.0
# elbows: 608ZZ 8 x 22 x 7 on M8. Shoulders: 608ZZ on a printed stub, no screw. Wrists: 625ZZ 5 x 16 x 5 on M5
STUB_D, STUB_RIB = 7.7, 0.12                         # with six ridges on it: 7.94 in the 8 mm bore
EB_D, EB_H, EB_B, EB_SEAT, EB_PIN = 22.0, 7.0, 8.0, 22.4, 8.4
BRG_D, BRG_H, BRG_B = 16.0, 5.0, 5.0; BRG_SEAT = 16.4; PIN = 5.4
SEAT_RIB = 0.15                                      # six ridges in every bearing seat: 0.1 mm wider than the bearing between them
# MG995, maker's table (towerpro.com.tw, A to F): height 42.7, length 40.9, case 37, width 20, over ears 54, ears at 26.8
S_TOP, S_L, S_CASE, S_W, S_EARL, S_EAR_Z = 42.7, 40.9, 37.0, 20.0, 54.0, 26.8
S_EAR_T, S_SHAFT, S_HX, S_HY = 2.5, 10.2, 49.5, 10.0   # not in the table: ear thickness, shaft to case end, ear holes (slots take the spread)
HORN_T, HORN_Z, HORN_HUB = 2.2, 45.0, 9.0              # arm horn: plate from 45.0 to 47.2 above the servo bottom, hub
HORN_W, HORN_LONG, HORN_SHORT = 6.0, 19.0, 11.0        # arm width, long arm along the crank, other arms trimmed (measure yours)
ST_IN, ST_LEG, ST_Y, ST_TOP, ST_PIN = 11.0, 4.0, 8.0, 3.0, 4.0   # staple over a servo ear: inside half width, leg, width, bar, its pin
SERVO_Z = Z0 - HORN_Z; SHELF_Z = SERVO_Z + S_EAR_Z; SHELF_T = 6.0
# MG90S, maker's table (towerpro.com.tw, A to F): height 32.5, length 22.8, case 28.4, width 12.4, over ears 32.1, ears at 18.5
M_TOP, M_L, M_CASE, M_W, M_EARL, M_EAR = 32.5, 22.8, 28.4, 12.4, 32.1, 18.5
M_EAR_T, M_SHAFT, M_HOLES = 2.5, 5.9, 28.2             # read from the drawings
M_HUB, M_ARM_W, M_ARM_L = 7.2, 5.0, 10.0               # supplied horn: hub, arm width, length after trimming both arms
M_ARM_0, M_ARM_1 = 5.9, 7.1                            # arm plate above the case top
M_CL_ARM = 18.0                                        # the same horn trimmed for the larger clamp gear
CASE_Y = 9.0                                           # case top of the lift servo beside the gear
# probe: receptacle R75-2W 1.32 x 26.5 (hole 0.2 larger) with a P75 pin
PR_D, PR_L, PR_HOLE = 1.32, 26.5, 1.52      # small holes print too narrow: run a 1.5 mm drill through
# probe lift
SLD_X, SLD_Y = 10.0, 14.0; SLD_C = -14.0    # slider section, centre behind the tip (4 mm further back: room for the touch sensor over the tip)
LIFT_N = 16; LIFT_R = LIFT_N / 2; SLOT_Y = 3.5
RACK_X = SLD_C - SLD_X / 2                  # rear face, the teeth stick out 0.15 mm
RACK_P = 0.7                                # pitch line of the rack behind that face: leaves room between the slider and the collar of the pinion
PIN_X = RACK_X + RACK_P - LIFT_R; PIN_Z = HB + 30.0
GUIDE_TOP = HB + 54.0; GW = 2.75
# clamp: 4 flat pads, one on every side of the board, each on its own MG90S. Any rectangle or circle ends up in the middle.
# Frame of one pad: u outwards along its axis, v across. The key line runs D_K beside the axis, the pad face covers PAD_V0..PAD_V1.
CL_N = 40; CL_R = CL_N / 2; CL_V = 8.0; KEY_W = 12.0; KEY_L = 36.0
B_MIN, B_MID, B_MAX, OPEN_MAX = 60.0, 100.0, 160.0, 3.0   # small jaws below B_MID, large jaws from B_MID
OFF_L = 8.0; OFF_S = OFF_L + (B_MID - B_MIN) / 2   # slide key behind the pad face: large and small pads
D_K, PAD_V0, PAD_V1, LIP, LIP_T = 21.0, -17.0, -1.0, 1.5, 2.1   # key line from the axis, pad face across the key line, lip over the board and its thickness
U0, U1 = B_MID / 2 + OFF_L, B_MAX / 2 + OPEN_MAX + OFF_L   # way of the slide key
CL_U = 99.0                                 # clamp pinion, outside the way: the servo plates of the two axes miss each other
RACK_A, RACK_B = 18.0, CL_U + 8 - U0         # rack from the key backwards and forwards
RACK_T = 8.0; RACK_TOP = DECK_Z - DECK_T - ZGAP; CL_SERVO_TOP = RACK_TOP - RACK_T - 4.0   # case top of the clamp servo
PLATE_U, PLATE_V, PLATE_H = 23.8, 3.0, 6.0  # sliding servo plate: half width, edge depth, thickness
TIP_GAP, LINE_GAP, LINE_BEND, DEEP = 24.5, 35.0, 480.0, 13.5   # how far apart the two tips have to be: the same rule as spare() in the firmware (arm_math.h)
# position sensing (sizes from seller listings, they vary: measure yours)
MAG_D, MAG_H = 6.0, 2.5                     # diametric magnet of the AS5600, pressed and glued into the top of each crank stub
SEN_W, SEN_T, SEN_CHIP, SEN_AIR = 23.0, 1.6, 1.8, 1.5   # common white AS5600 module: 23 x 23 mm board, thickness, SOIC-8 chip height, air gap chip to magnet
SEN_HOLE_PITCH, SEN_PEG_D = 17.0, 2.6        # its four corner holes (17 mm apart, 3.0-3.7 mm on different makers' boards); printed pegs fit any of them
SEN_UNDER = 2.0                              # room under the board for the chip side parts and the header solder tails
OPT_L, OPT_W, OPT_H, OPT_SLOT = 13.0, 6.3, 10.0, 5.0    # ITR9608 slot sensor: across the slot, along it, height, slot width
PR_TRAVEL = 2.5                             # the receptacle floats this far up in the slider: the touch stroke

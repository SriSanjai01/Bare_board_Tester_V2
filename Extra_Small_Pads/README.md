# Extra small clamp pads, for boards under 60 mm

An extra print, only if you have such boards. The machine and its 38 print files stay exactly as they are: these pads go on the same racks with the same pins.

| File | Pieces | Where |
|---|---|---|
| `pad_extra_small_20-60mm_x2` | 2 | left and right |
| `pad_extra_small_mirror_20-60mm_x2` | 2 | front and back |

Print them like all the other parts: PLA, 0.4 mm nozzle, 0.2 mm layers, 4 walls, 35 % infill, no support. All four together: about 40 g and 3 hours. They carry the letters XS.

![The two files, and the pads round three boards](extra_small_pads.png)

## Which pads for which board

| This side of the board is | Pads |
|---|---|
| 100 to 160 mm | large |
| 60 to 99 mm | small |
| 20 to 59 mm | extra small |

Look at the width and the depth one by one. A board 50 mm wide and 130 mm deep needs extra small pads at the left and right, and large pads at the front and back. The Set-up page of the dashboard says it for the size you type.

- Smallest board: 40 x 40 mm.
- A long board may be narrower, down to 20 mm, if its width and depth add up to 100 mm or more: 80 x 20 or 110 x 25 mm.
- Round boards: from 51 mm across.

## Change the pads

1. Dashboard, **Set-up**, Clamp: type 160 and 160 and press **Open**. Then press **Motors off**. Only with the clamp this far open do the long pads pass each other.
2. Pull the pins out by their heads and slide the old pads off, towards the middle.
3. Slide the new pads on from the middle outwards, until the pin holes are in line. Press the pins in from above.
4. Type the size of your board and press **Open**. Put the board in, then hold **Hold to close**.

The set-up stays as it is. You need firmware 2.4 or newer.

## What a small board means for the test

The two probe heads need at least 25 mm between their needles. So on a small board only a part of the connections can be tested. The dashboard says how many are left for the multimeter.

Checked in CAD only: 149 board sizes, no part touches another. Nothing has been printed yet.

Made with `CAD/Model_Source/extra_small_pads.py`.

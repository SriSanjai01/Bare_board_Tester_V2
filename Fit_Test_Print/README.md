# Print this first

Two small plates, cut out of the real parts, so they fit exactly like the real joints. Print them with the printer, the PLA and the settings you will use for everything: 0.4 mm nozzle, 0.2 mm layers, 4 walls, 35 % infill, no support.

| Plate | What it tests | PLA | Time on an old printer |
|---|---|---|---|
| `fit_test_1_joints` | the joints between printed parts | about 20 g | about 1.5 hours |
| `fit_test_2_bought_parts` | bearings, motor horns, sensors, probe holder | about 21 g | about 1.5 hours |

**2.85 mm filament:** set the filament diameter in the slicer to 2.85 mm. Nothing else changes.

![Plate 1](fit_test_1_joints.png)

![Plate 2](fit_test_2_bought_parts.png)

## How to read plate 1

| What you see | What to do |
|---|---|
| B goes into A with light taps and stays. D slides through C with a light push. E goes into the hole of A | It fits. Print everything with exactly these settings |
| B does not go into A, or D sticks in C | In the slicer set Horizontal Expansion (Cura) or XY Size Compensation (PrusaSlicer) to -0.1 mm and print plate 1 again. Still too tight: -0.2 mm |
| B falls out of A, or D rattles in C | The same setting to +0.1 mm and print plate 1 again |
| Only the edge that lay on the print bed is too wide | File that edge. The nozzle is a little too close to the bed |

A joint that is only a little tight: file the thin ridges, not the tab. Never scale the parts, the motors and bearings would no longer fit.

## How to read plate 2

| Piece | What to do if it does not fit |
|---|---|
| F, G, H bearings | File the small ridges a little |
| I, J motor horns | Measure your horn and change its size in the model before you print the cranks and gears |
| K AS5600 board | Your board may have another size: measure it before you print the shoulder bridges |
| L touch sensor and probe holder | Run a 1.5 mm drill through the hole for the probe holder |
| M MG995 | The motor must drop through the frame |
| N, O ring and cap | They slide on the probe holder. Run a 1.5 mm drill through them if they are too tight |

The sizes of the bought parts are in `CAD/Model_Source/parts/params.py`.

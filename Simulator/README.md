# Real-world simulator for the V2 firmware

Runs the **real firmware** (compiled for a RISC-V emulator) inside a **simulated machine**:

- arm and head outlines taken from the CAD model, so the simulation can tell when the arms would hit each other
- servos with real flaws: fitting error, speed, dead band, gear play and non-linearity
- probe lifts with the 2 mm spring, the clamp pads with their 1.5 mm lip over the board edge
- printed arms that are not exactly like the drawing (motor shafts up to 0.5 mm off, lengths up to 0.3 mm, as from an old printer)
- a board with hidden opens and shorts, drilled holes, any outline
- the four AS5600 angle sensors (each with its own magnet error and noise) behind the I2C multiplexer, and the two probe touch sensors

A simulated person does the set-up (probe heights, touch measuring, 5 crosses per arm, clamp trims at 100 and 160 mm), then 27 scenarios run:
dirty probe tip, noise on the sense wire, touching probe wires, a weak supply, worn servos, a board put in turned,
a horn that slipped while off (Relearn) or during a test, a screwdriver in the way of an arm, a clamp gear one tooth off,
pads at the edge, pads beside the middle line, drilled pads, a 160 mm board, a 40 x 40 mm board, a long narrow board, a board bigger or smaller than loaded,
round boards of 100 and 60 mm, a round board put in far too turned, a board with cut-outs,
a sticking probe, an unplugged or shorted touch sensor, an unplugged angle sensor.

This is a simulation. It does not replace testing on the real machine.

## Run it

You need Node.js 22 or newer.

    cd Simulator/host
    node emu.js sim.elf 20 8310

Then open http://localhost:8310/lab/ and press **Run every scenario**.

From the command line instead: `node world/run.mjs 8310` (with the emulator running).

`sim.elf` is built from `Firmware/v2_tester` with `bash mk.sh sim` (needs the ESP32 package of the Arduino IDE and the ArduinoJson library).

## The other tests

`bash emus.sh 8320 13` starts 13 emulators on the ports 8320 to 8332. SEED=2 in front of a command gives other random numbers.

| Test | What it checks |
|---|---|
| `bash matrix.sh` | every command in every state of the machine, about 15,800 combinations: accepted or refused as it should be, nothing collides, no motor starts by itself |
| `bash scen.sh 8320 13 runs/scen` | the 27 scenarios, shared out over 13 emulators |
| `bash machines.sh 8320 1 runs/machines` | 26 different machines, each printed and put together with its own errors, are set up from nothing and test a board with pads in all corners |
| `python drive.py 1` | a whole day at one machine over its network page and its USB cable, written apart from the other tests (in Python, none of their code). 1 = the machine and all random numbers. It starts its own emulator |
| `node world/cuts.mjs 8320 1 400` | a test broken off at random moments (Stop, emergency stop, power cut, cable pulled, a blocked arm): the machine must get going again |
| `node world/lineup.mjs 8320 1 10` | round boards lined up by eye, and every way to get it wrong |
| `bash proofs.sh 8320 13 runs/proofs` | the faults found in earlier reviews stay fixed |
| `node world/border.mjs 1 40` | how much air is left between the arms along the whole limit of what the firmware allows, place by place: on an exact machine, and on 40 machines from an old printer |
| `node world/worst.mjs` | the same at the tightest places, if every printing error of both arms adds up the wrong way at the same time (about 5 minutes; `0 12` to `11 12` do a twelfth each) |
| `node world/gaps.mjs 0 1 5` | every pair of probe positions the firmware calls safe, against the outlines of the 3D model |
| `bash gapsprint.sh 25 600 runs/gapsprint` | random pairs close to the limit on 300 printed machines, with the tips up to 0.5 mm off |
| `node world/passing.mjs 1 30` | how near the arms pass each other on the move: random moves, driven through servos with delay, play and dead band on machines from an old printer (`DIP=0` in front of it: without the dip of the motors, and they nearly touch) |
| `node world/lag.mjs 8320 1 0.7 0.5` | slower servos |
| `bash plan.sh 1 4 20` | the test planner against brute force, on random boards |
| `node moves.mjs 1 300000` | the planned arm moves (make `moves_dump.txt` first, see the top of the file) |

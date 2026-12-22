# Real-world simulator for the V2 firmware

Runs the **real firmware** (compiled for a RISC-V emulator) inside a **simulated machine**:

- arm and head outlines taken from the CAD model, so the simulation can tell when the arms would hit each other
- servos with real flaws: fitting error, speed, dead band, gear play and non-linearity
- probe lifts with the 2 mm spring, the clamp pads with their 1.5 mm lip over the board edge
- a board with hidden opens and shorts
- the four AS5600 angle sensors (each with its own magnet error and noise) behind the I2C multiplexer, and the two probe touch sensors

A simulated person does the set-up (probe heights, touch measuring, 5 crosses per arm, clamp trims at 100 and 160 mm), then 20 scenarios run:
dirty probe tip, noise on the sense wire, touching probe wires, a weak supply, worn servos, a board put in turned,
a horn that slipped while off (Relearn) or during a test, a screwdriver in the way of an arm, a clamp gear one tooth off,
pads at the edge, pads beside the middle line, a 160 mm board, a board bigger or smaller than loaded,
a sticking probe, an unplugged or shorted touch sensor, an unplugged angle sensor.

Last run (2026-12-22): all 20 pass. A blocked arm is stopped after about 0.2 s of pushing; needles land within 0.6 mm of the pad centre.

This is a simulation. It does not replace testing on the real machine.

## Run it

You need Node.js 20 or newer.

    cd Simulator/host
    node emu.js sim.elf 20 8310

Then open http://localhost:8310/lab/ and press **Run every scenario**.

From the command line instead: `node world/run.mjs 8310` (with the emulator running).

`sim.elf` is built from `Firmware/v2_tester` with `mk.sh` (needs the ESP32 RISC-V compiler from the Arduino ESP32 package).

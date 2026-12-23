# bash mk.sh <name> [more options]   compiles <name>.cpp for the RISC-V emulator (emu.js) -> <name>.elf. The firmware comes from ../v2_tester or Firmware/v2_tester.
# Needs the ESP32 package of the Arduino IDE (its RISC-V compiler) and the ArduinoJson library.
L=$(cygpath "$LOCALAPPDATA" 2>/dev/null || echo "$HOME/.arduino15"); R=$(ls -d "$L"/Arduino15/packages/esp32/tools/esp-rv32/*/bin 2>/dev/null | tail -1)
J=$(ls -d "$HOME"/OneDrive/Documents/Arduino/libraries/ArduinoJson/src "$HOME"/Documents/Arduino/libraries/ArduinoJson/src "$HOME"/Arduino/libraries/ArduinoJson/src 2>/dev/null | head -1)
F="-march=rv32imc_zicsr_zifencei -mabi=ilp32 -Os -ffunction-sections"
[ sys.o -nt sys.c ] || "$R/riscv32-esp-elf-gcc.exe" $F -c sys.c -o sys.o
"$R/riscv32-esp-elf-g++.exe" $F -std=gnu++2b -nostartfiles -Wl,--gc-sections -Wl,-Ttext-segment=0x10000 -fno-threadsafe-statics -I. -I.. -I../../Firmware ${J:+-I"$J"} $2 "$1.cpp" start.S sys.o -o "$1.elf" >"$1.err" 2>&1; grep -E "error:|undefined ref" "$1.err" | cut -c1-260 | head -${3:-15}

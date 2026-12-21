R=$(ls -d /c/Users/User/AppData/Local/Arduino15/packages/esp32/tools/esp-rv32/*/bin); F="-march=rv32imc_zicsr_zifencei -mabi=ilp32 -Os -ffunction-sections"
[ sys.o -nt sys.c ] || $R/riscv32-esp-elf-gcc.exe $F -c sys.c -o sys.o
$R/riscv32-esp-elf-g++.exe $F -std=gnu++2b -nostartfiles -Wl,--gc-sections -Wl,-Ttext-segment=0x10000 -fno-threadsafe-statics -I. $2 "$1.cpp" start.S sys.o -o "$1.elf" 2>"$1.err"; grep -E "error:|undefined ref" "$1.err" | cut -c1-260 | head -${3:-15}

# bash plan.sh <first seed> <how many seeds> <boards each>   the planner against brute force
for ((s=$1;s<$1+$2;s++)); do mkdir -p pt$s; printf "#define SEED $s\n#define N $3\n" > pt$s/plan_seed.h; sed "s#\"plan_seed.h\"#\"pt$s/plan_seed.h\"#" plan_test.cpp > plan_t$s.cpp; (bash mk.sh plan_t$s | grep "error:"; timeout 300 node emu.js plan_t$s.elf 1 0 > pt$s/out.txt 2>&1; rm -f plan_t$s.cpp plan_t$s.err plan_t$s.elf) & done; wait
for ((s=$1;s<$1+$2;s++)); do tail -4 pt$s/out.txt; done

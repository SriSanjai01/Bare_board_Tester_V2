# bash scen.sh <first port> <emulators> <output folder>   the 27 scenarios, shared out over the emulators
o=$3; mkdir -p "$o"; L=(normal line edge turned slip sliprun round big holes block smallboard touchstuck round60 touchdead touchshort sensordead clamptooth dirty roundfar noise wires weak worn bigger notched tiny narrow)
for ((e=0;e<$2;e++)); do l=(); for ((i=e;i<${#L[@]};i+=$2)); do l+=(${L[$i]}); done; timeout 580 node world/run.mjs $(($1+e)) "${l[@]}" > "$o/s$e.txt" 2>&1 & done; wait
cat "$o"/s*.txt | cut -c1-330

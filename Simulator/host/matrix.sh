# bash matrix.sh [output folder] [first port]   every command in every state, in 13 parts on 13 emulators (first port usually 8320), about 9 minutes
o=${1:-runs/matrix}; f=${2:-8320}; mkdir -p "$o"; for k in 0 1 2 3 4 5 6 7 8 9 10 11 12; do PARTS=13 timeout 1500 node world/matrix.mjs $((f+k)) $k > "$o/m$k.txt" 2>&1 & done; wait
grep -h FAIL "$o"/m*.txt | cut -c1-240 | sort | uniq -c | sort -rn | head -40; grep -h "^part" "$o"/m*.txt | awk '{n+=$3;for(i=1;i<=NF;i++){if($i~/^accepted/)a+=$(i-1);if($i=="wrong")w+=$(i-1)}}END{print n" combinations, "a" accepted, "w" wrong, parts "NR}'

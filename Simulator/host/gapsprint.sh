# bash gapsprint.sh <machines per process> <pairs each> <output folder>   8 processes with old-printer arms, 2 exact, 2 twice as bad
o=$3
mkdir -p "$o"
for k in 0 1 2 3 4 5 6 7 8 9 10 11; do
  p=1
  if [ $k -ge 8 ]; then p=0; fi
  if [ $k -ge 10 ]; then p=2; fi
  timeout 300 node world/gapsprint.mjs $((k*400+1)) $1 $2 $p > "$o/gp_$k.txt" 2>&1 &
done
wait
cat "$o"/gp_*.txt | cut -c1-260

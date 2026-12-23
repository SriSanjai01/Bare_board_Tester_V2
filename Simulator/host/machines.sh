# bash machines.sh <first port> <first machine> <output folder>   26 machines on 13 emulators, each with its own printing errors:
# 20 from an old printer, 4 twice as bad, 2 exact
o=$3
mkdir -p "$o"
for k in 0 1 2 3 4 5 6 7 8 9 10 11 12; do
  p=1
  if [ $k -ge 10 ]; then p=2; fi
  if [ $k -eq 12 ]; then p=0; fi
  timeout 500 node world/machines.mjs $(($1+k)) $(($2+2*k)) 2 $p > "$o/m$k.txt" 2>&1 &
done
wait
cat "$o"/m*.txt | grep -v "^ *$" | cut -c1-260

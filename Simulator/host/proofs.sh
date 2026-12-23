# bash proofs.sh <first port> <emulators> <output folder>   every proof of world/bugs.mjs, shared out over the emulators
o=$3
mkdir -p "$o"
L=(estop learn clearcross relearn glitch dragjog afterpower together oldreason silent unplugged swapped stoparms closedown wrongcross nearpaper lowup oldsettings)
for ((e=0;e<$2;e++)); do
  l=()
  for ((i=e;i<${#L[@]};i+=$2)); do l+=(${L[$i]}); done
  timeout 400 node world/bugs.mjs $(($1+e)) "${l[@]}" > "$o/b$e.txt" 2>&1 &
done
wait
cat "$o"/b*.txt | cut -c1-330

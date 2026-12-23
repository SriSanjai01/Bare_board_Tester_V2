# bash emus.sh <first port> <how many> [elf] [fresh]   puts this firmware into the emulators on these ports. One that runs already takes the new file (fresh: it is restarted, for changes in emu.js or world.js).
# Each emulator notes its process number in pids/<port>; only a process that is ours and still listens there is stopped.
mkdir -p pids; f=${3:-sim.elf}; start=(); L=$(netstat -ano | grep LISTENING)
for ((p=$1;p<$1+$2;p++)); do if [ "$4" != fresh ] && curl -s -m 5 "http://127.0.0.1:$p/world/elf?f=$f" | grep -q '"ok":true'; then continue; fi
  q=$(echo "$L" | grep "127.0.0.1:$p " | awk '{print $5}'); if [ -n "$q" ]; then if [ "$(cat pids/$p 2>/dev/null)" = "$q" ] || powershell -NoProfile -c "(Get-CimInstance Win32_Process -Filter 'ProcessId=$q').CommandLine" | grep -q "emu.js"; then taskkill //PID $q //F >/dev/null 2>&1; fi; fi; start+=($p); done
for p in "${start[@]}"; do rm -f pids/$p; (node -e "require('fs').writeFileSync('pids/$p',String(process.pid));process.argv=['node','emu.js','$f','30','$p'];require('./emu.js')" >/dev/null 2>&1 </dev/null &); done
for ((k=0;k<160;k++)); do n=$(netstat -ano | grep LISTENING | grep -cE "127.0.0.1:($(seq -s '|' $1 $(($1+$2-1)))) "); [ "$n" -ge "$2" ] && break; sleep 0.25; done; echo "$n of $2 emulators listen, ${#start[@]} started"

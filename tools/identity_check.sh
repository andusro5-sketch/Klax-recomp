#!/bin/bash
# Recompiler identity check: runs scripted and random situations (the title and its top scores, the wave choice,
# play from each of the three starting waves with several random players, long games to game over and back to the
# title, the game's own pause) twice -- pure 6502 emulation and recompiled C -- and compares the whole 64K RAM
# afterwards. Every line must say "0 diff".
#   usage: tools/identity_check.sh path/to/klax-headless path/to/klax_tape.bin [jobs]
# With MODE=cov it instead collects coverage (.cov) and executed-code images (.img) for tools/recomp.py.
H=${1:?klax-headless}; T=${2:?klax_tape.bin}; J=${3:-2}; D=${OUT:-identity_out}; mkdir -p "$D"
# title: fire; wave choice: fire (wave 1), or right for 4 / 15 frames first (waves 6 and 11); the wave's screen: fire
S1="$D/wave1.txt";  printf '0 -\n300 C\n310 -\n700 C\n710 -\n1000 C\n1010 -\n' > "$S1"
S6="$D/wave6.txt";  printf '0 -\n300 C\n310 -\n600 R\n604 -\n700 C\n710 -\n1000 C\n1010 -\n' > "$S6"
S11="$D/wave11.txt"; printf '0 -\n300 C\n310 -\n600 R\n615 -\n700 C\n710 -\n1000 C\n1010 -\n' > "$S11"
P="$D/pause.txt";   printf '0 -\n300 C\n310 -\n700 C\n710 -\n1000 C\n1010 -\n1300 L\n1400 X\n1410 -\n1600 P\n1605 -\n2200 P\n2205 -\n2300 R\n2400 X\n2410 -\n' > "$P"
list() {
  echo "title|8000|"
  for s in 1 2 3 4 5 6; do echo "wave1_$s|9000|-i $S1 -r $s"; done
  for s in 1 2; do echo "wave6_$s|9000|-i $S6 -r $((s+10))"; done
  for s in 1 2; do echo "wave11_$s|9000|-i $S11 -r $((s+20))"; done
  for s in 7 8; do echo "long_$s|30000|-i $S1 -r $s"; done
  echo "pause|2600|-i $P"
}
run() {
  IFS='|' read n f a <<< "$1"
  if [ "$MODE" = cov ]; then "$H" "$T" $f $a -noport -cov "$D/$n.cov" -cimg "$D/$n.img" > "$D/$n.log" 2>&1
  else "$H" "$T" $f $a -noport -dumpram "$D/$n.ref" >/dev/null 2>&1; "$H" "$T" $f $a -dumpram "$D/$n.rc" > "$D/$n.rlog" 2>&1
       echo "$n: $(cmp -l "$D/$n.ref" "$D/$n.rc" | wc -l) diff, $(grep -o '[0-9.]*% of' "$D/$n.rlog") native"; fi
}
export -f run; export H T D MODE
list | xargs -P "$J" -I{} bash -c 'run "{}"' | sort

#!/bin/bash
# N bot matches, half with each hero on the blue side; prints winner and length
cd "$(dirname "$0")/.."; N=${1:-12}; rm -f Saved/b_*.txt
for i in $(seq 1 $N); do ( [ $((i%2)) = 0 ] && A=-MobaHunter || A=; timeout 560 bash Tools/autotest.sh $i $A | grep END > Saved/b_$i.txt ) & [ $((i%5)) = 0 ] && wait; done; wait
python - <<'P'
import glob,re
w={'blue':0,'red':0,'none':0};T=[];K=[];B=[];tr=0
for f in sorted(glob.glob('Saved/b_*.txt')):
    s=open(f).read()
    if not s: print('no result',f); continue
    w['none' if 'limit' in s else 'blue' if 'blue wins' in s else 'red']+=1; T.append(round(int(re.search(r't=(\d+)',s)[1])/60,1)); a=re.search(r'score (\d+)-(\d+)',s); K.append(f'{a[1]}-{a[2]}'); B.append(int(re.search(r'boss (\d+)',s)[1])); tr+='trophy -' not in s
print(w,'minutes',T,'score',K,'bosses',B,'matches with trophy',tr)
P

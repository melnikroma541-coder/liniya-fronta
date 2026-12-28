#!/bin/bash
# N bot matches: winners, length and how every hero does. balance.sh 20 [first seed]
cd "$(dirname "$0")/.."; N=${1:-12}; F=${2:-1}; rm -f Saved/b_*.txt
for i in $(seq $F $((F+N-1))); do ( timeout 900 bash Tools/autotest.sh $i | grep END > Saved/b_$i.txt ) & [ $(((i-F+1)%5)) = 0 ] && wait; done; wait
python - <<'P'
import glob,re
from collections import defaultdict
w={'blue':0,'red':0,'none':0};T=[];g=[];H=defaultdict(lambda:[0,0,0,0,0,0])
for f in sorted(glob.glob('Saved/b_*.txt')):
    s=open(f).read()
    if not s: print('no result',f); continue
    win='none' if 'limit' in s else 'blue' if 'blue wins' in s else 'red'; w[win]+=1; T.append(round(int(re.search(r't=(\d+)',s)[1])/60,1)); g.append(int(re.search(r'ganks (\d+)',s)[1]))
    for side,part in (('blue',s.split('| blue')[1].split('| red')[0]),('red',s.split('| red')[1])):
        for n,l,k,d,c in re.findall(r'([A-Z][a-z]{2})(\d+):(\d+)/(\d+)/(\d+)',part): h=H[n]; h[0]+=1; h[1]+=side==win; h[2]+=int(k); h[3]+=int(d); h[4]+=int(c); h[5]+=int(l)
print(w,'average minutes',round(sum(T)/max(1,len(T)),1),sorted(T),'ganks',round(sum(g)/max(1,len(g)),1))
for n,h in sorted(H.items(),key=lambda x:-x[1][1]/x[1][0]): print(f'{n} games {h[0]:3d} wins {100*h[1]/h[0]:3.0f}%  level {h[5]/h[0]:4.1f}  kills {h[2]/h[0]:4.1f} deaths {h[3]/h[0]:4.1f} creeps {h[4]/h[0]:4.0f}')
P

# From the title to the galaxy select of Sky Station: tools/route-sky-station.sh NAME (with tools/live.sh NAME running)
export PYTHONUTF8=1; P="/c/msys64/clang64/bin/python tools/pilot.py build/runs/$1"
rm -f build/runs/$1/world.txt; until grep -q PeachCastle build/runs/$1/world.txt 2>/dev/null; do sleep 1; done; sleep 25
V=$(/c/msys64/clang64/bin/python -c "
o=['0:leftx=1']
for i in range(55):
    t=1+i*2; o+=['%g:a=1'%t,'%g:a=0'%(t+.35),'%g:x=1'%(t+1),'%g:x=0'%(t+1.08)]
o+=['111:leftx=0']
print(' '.join(o))"); $P pad "$V" where
$P go 171202 10590 104453 180 spin wait 3 go 172000 10590 102500 250 go 171836 10572 101053 250 go 172556 10861 100197 250 go 172500 11000 98500 300
$P skip 30 to スーパースピン 120 jump pad "0:x=1 0.4:x=0" pad "0:x=1 0.4:x=0" wait 8 where
$P wait 22 pad "0:rightstick=1 0.2:rightstick=0" wait 1 jump wait 6

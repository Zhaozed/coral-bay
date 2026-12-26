from pathlib import Path
import json,re,subprocess
root=Path('AquariumHome')
s=Path('simulator.html').read_text()
art=re.search(r'const reefSprites=(.*);',s)[1]
(root/'Sprites.js').write_text('const reefSprites='+art+';\n')
items=json.loads(art)
def rgb(c):return ((c>>8)&63488)|((c>>5)&2016)|((c>>3)&31)
# Rasterize the simulator's fixed scenery once.
js="""const map=new Map(),cfg={plants:true,bg:'black',bubbles:false},g={fillRect(){}};
function rect(x,y,w,h,c){for(let j=0;j<h;j++)for(let i=0;i<w;i++)map.set(240*(Math.round(y)+j)+Math.round(x)+i,parseInt(c.slice(1),16))}
"""+s[s.index('const sand='):s.index('const names=')]+'water();console.log(JSON.stringify([...map]))'
back=json.loads(subprocess.check_output(['node','-e',js]))
with (root/'Sprites.h').open('w') as f:
 print('#pragma once\nstruct Sprite {int w,h;uint16_t pal[16];uint8_t px[1024];};\nstatic constexpr Sprite art[]={',file=f)
 for w,h,pal,pixels in items:
  print('{',w,',',h,',{',','.join(map(str,map(rgb,pal))),'},{',','.join(map(str,pixels)),'}},',file=f)
 print('};\nstatic constexpr uint16_t sandCoral[][2]={',file=f)
 for n,c in back:
  assert 0<=n<57600
  print('{%d,%d},'%(n,rgb(c)),file=f)
 print('};',file=f)

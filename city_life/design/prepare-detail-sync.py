"""Prepare editable design leaves from the compiled world and runtime setup."""
import json
from pathlib import Path
H=Path(__file__).resolve().parent
w=json.loads((H/'detailed.world.json').read_text());terrain=[];castles=[];plots=[]
def walk(ns,x=0,y=0,parents=()):
 for n in ns:
  if not n.get('export',True):continue
  xx=x+n.get('x',0);yy=y+n.get('y',0);p=n.get('params',{})
  if n['kind']=='terrain':
   t=dict(n);t['polygon']=[[round(a+xx,3),round(b+yy,3)] for a,b in n['polygon']];t['x']=0;t['y']=0;t['owner_path']=list(parents);terrain.append(t)
  if n.get('city_recipe')=='castle':castles.append(dict(id=n['id'],name=n['name'],x=xx,y=yy,floor=yy+p['height'],w=p['width'],reward=20 if 'Small' in n['name'] else 30 if 'Medium' in n['name'] else 50))
  if n.get('city_recipe')=='building-plot':plots.append(dict(id=n['id'],x=xx,y=yy+p['surface_y'],w=p['width']))
  walk(n.get('children',[]),xx,yy,parents+(n['id'],))
walk(w['nodes']);terrain.sort(key=lambda t:(t.get('order',0),t['id']))
(H/'detail-sync-data.json').write_text(json.dumps(dict(terrain=terrain,castles=castles,plots=plots),separators=(',',':')))

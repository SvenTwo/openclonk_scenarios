#!/usr/bin/env python3
"""Build the City Life blockout from world JSON or its typed Figma snapshot."""
import argparse, copy, json, math, sys, shutil, hashlib
from pathlib import Path
HERE=Path(__file__).resolve().parent
REPO=HERE.parent
sys.path.insert(0,str(REPO/'tools/agentic-editing'))
from ocworld.checkout import engine_checkout
from ocworld.figma import normalize_snapshot
from ocworld.compiler import compile_world, _verify_output
from ocworld.geology import mixed_geology
from ocworld.terrain import sample_profile
from ocworld.generation import _recipe
from ocworld.natural_world import _corridor, _room
from ocworld.model import stable_hash


def terrain(key,points,material,order,channel='fg'):
    return dict(id=key,kind='terrain',polygon=points,material=material,order=order,channel=channel,operation='paint')


def rect(key,x,y,w,h,material,order,channel='fg'):
    return terrain(key,[[x,y],[x+w,y],[x+w,y+h],[x,y+h]],material,order,channel)


def detail(source):
    world=copy.deepcopy(source)
    ground=next(n for n in world['nodes'] if n.get('city_recipe')=='coast')
    p=ground['params'];w=p['width'];h=p['height'];controls=p['profile']
    surface=[]
    for a,b in zip(controls,controls[1:]):
        for i in range(max(2,math.ceil((b[0]-a[0])/40))):
            t=i/max(2,math.ceil((b[0]-a[0])/40));x=a[0]+(b[0]-a[0])*t
            y=a[1]+(b[1]-a[1])*(t*t*(3-2*t))+10*math.sin(x/95)*math.sin(math.pi*t)**2
            surface.append([round(x,3),round(y,3)])
    surface.append(controls[-1]);water=p['water_level']
    base=[rect('sea',0,water,1450,h-water,'Water-water',5),terrain('earth',surface+[[w,h],[0,h]],'Earth-earth',10)]
    deep=[[x,max(y+150,h-430+45*math.sin(x/300))] for x,y in surface]
    base.append(terrain('bedrock',deep+[[w,h],[0,h]],'Rock-rock',11))
    sand=[q for q in surface if q[0]<=1800];base.append(terrain('sand',sand+[[x,y+65] for x,y in reversed(sand)],'Sand-sand',12))
    clusters=p['geology_clusters']
    patches=mixed_geology(base,surface,w,h,'city-life-geology',20,.55)
    # Correlated spatial density: lenses cluster around provinces, with quieter
    # host-texture stretches between them instead of an even repeating scatter.
    for patch in patches:
        cx=sum(x for x,y in patch['polygon'])/len(patch['polygon'])
        cy=sum(y for x,y in patch['polygon'])/len(patch['polygon'])
        weight=max(math.exp(-2*((cx-(c['x']+c['width']/2))/(c['width']*.8))**2-2*((cy-(c['y']+c['height']/2))/(c['height']*.8))**2) for c in clusters)
        chance=int(stable_hash(patch['id'])[:8],16)/0xffffffff
        if chance<.16+.84*weight:base.append(patch)
    for c in clusters:
        veins=_recipe('veins',dict(width=c['width'],height=c['height'],count=c['count'],length=[100,310],thickness=[20,78],bend=.2,materials=c['materials'],order=40),'city-'+c['id'])
        for n in veins:
            n['id']=c['id']+'/'+n['id'];n['x']=c['x'];n['y']=c['y']
        base+=veins
    for n in base:n['id']='ground/'+n['id']
    ground['children']=base
    def descend(nodes):
        for node in nodes:
            if not node.get('export',True):continue
            recipe=node.get('city_recipe');p=node.get('params',{})
            if recipe=='castle':
                cw,ch=p['width'],p['height'];key=node['id'];out=[]
                def add(k,x,y,ww,hh,mat='Brick-brick',order=100,channel='fg'):
                    out.append(rect(key+'/'+k,x,y,ww,hh,mat,order,channel))
                # Empty interior rooms are background masonry, not a solid mound.
                tower=max(36,min(84,cw*.15));body_top=ch*.34
                add('hall',0,body_top,cw,ch-body_top)
                add('left-tower',0,32,tower,ch-32);add('right-tower',cw-tower,32,tower,ch-32)
                add('foundation',-16,ch,cw+32,100)
                for k,x,ww,top in [('hall-room',tower, cw-2*tower,body_top+16),('left-room',12,tower-24,52),('right-room',cw-tower+12,tower-24,52)]:
                    add(k,x,top,ww,ch-top-12,'Tunnel-brickback',102)
                    add(k+'-back',x,top,ww,ch-top-12,'Tunnel-brickback',102,'bg')
                door=max(32,min(76,cw*.15));add('gate',cw/2-door/2,ch-80,door,80,'Tunnel-brickback',103);add('gate-back',cw/2-door/2,ch-80,door,80,'Tunnel-brickback',103,'bg')
                for k,x,ww,top in [('left',0,tower,16),('right',cw-tower,tower,16),('hall',tower,cw-2*tower,body_top-16)]:
                    for i in range(max(1,int(ww//32))):add(k+'-merlon-'+str(i),x+i*32,top,16,20,order=104)
                for i,y in enumerate(range(int(ch)-150,int(body_top)+60,-150)):
                    add('gallery-'+str(i),tower,y,cw-2*tower-40,12,order=104)
                add('street-passage',-2,ch-72,cw+4,72,'Tunnel-brickback',105)
                add('street-back',-2,ch-72,cw+4,72,'Tunnel-brickback',105,'bg')
                node['children']=node.get('children',[])+out
            elif recipe=='building-plot':
                width=p['width'];sy=p['surface_y'];key=node['id']
                node['children']=[rect(key+'/clear-headroom',0,0,width,sy,'Sky',80),
                                  rect(key+'/level-ground',0,sy,width,p['height']-sy,'Earth-earth',81)]
            elif recipe=='mine':
                paths=p['paths'];out=[]
                for i,path in enumerate(paths):
                    poly=_corridor(path,p.get('passage_width',95),'city-mines-'+str(i))
                    for channel in ['fg','bg']:out.append(terrain(node['id']+'/passage-'+str(i)+'-'+channel,poly,'Tunnel-tunnel',70,channel))
                for i,(x,floor,rw,rh) in enumerate(p['rooms']):
                    poly=_room(x,floor,rw,rh,'city-room-'+str(i))
                    for channel in ['fg','bg']:out.append(terrain(node['id']+'/chamber-'+str(i)+'-'+channel,poly,'Tunnel-tunnel',70,channel))
                node['children']=out
            if recipe not in ('coast','mine','castle','building-plot'):descend(node.get('children',[]))
    descend(world['nodes'])
    world['materialized']=True;world['city_source_hash']=stable_hash(source)
    return world


def install_gameplay(source, fresh=False):
    output=HERE/'CityLife.ocs'
    _verify_output(output)
    base=HERE/'design/generated-base-script.c'
    if fresh: base.write_text((output/'Script.c').read_text())
    plots=[];castles=[]
    def walk(nodes,x=0,y=0):
        for n in nodes:
            if not n.get('export',True): continue
            xx=x+n.get('x',0);yy=y+n.get('y',0);p=n.get('params',{})
            if n.get('city_recipe')=='building-plot':
                plots.append(dict(x=int(xx),y=int(yy+p['surface_y']),w=p['width']))
            if n.get('city_recipe')=='castle':
                name=n['name'];reward=20 if 'Small' in name else 30 if 'Medium' in name else 50
                castles.append(dict(x=int(xx),floor=int(yy+p['height']),w=p['width'],name=name,reward=reward))
            walk(n.get('children',[]),xx,yy)
    walk(source['nodes'])
    def c4(items):
        return '['+','.join('{'+','.join(k+'='+json.dumps(v) for k,v in row.items())+'}' for row in items)+']'
    script=base.read_text().replace('func Initialize()\n{','func Initialize()\n{\n    CityInit();')
    script=script.replace('crew->CreateContents(Shovel);','crew->CreateContents(Shovel);\n    CityPlayer(plr,crew);')
    script+='\n'+(HERE/'gameplay/Jobs.c').read_text()
    script+='\nfunc CityPlotData() { return '+c4(plots)+'; }\nfunc CityCastleData() { return '+c4(castles)+'; }\n'
    (output/'Script.c').write_text(script)
    shutil.copytree(HERE/'gameplay/System.ocg',output/'System.ocg',dirs_exist_ok=True)
    manifest=json.loads((output/'manifest.json').read_text())
    manifest['files']={str(p.relative_to(output)):hashlib.sha256(p.read_bytes()).hexdigest() for p in output.rglob('*') if p.is_file() and p.name!='manifest.json'}
    (output/'manifest.json').write_text(json.dumps(manifest,indent=2)+'\n')


def main():
    parser=argparse.ArgumentParser();parser.add_argument('--source',type=Path,default=HERE/'design/world.json');parser.add_argument('--gameplay-only',action='store_true');args=parser.parse_args()
    source=json.loads(args.source.read_text())
    if source.get('format')=='openclonk-figma-snapshot':source=normalize_snapshot(source)
    if args.gameplay_only:
        install_gameplay(source)
        return
    world=detail(source)
    (HERE/'design/detailed.world.json').write_text(json.dumps(world,indent=2)+'\n')
    result=compile_world(world,HERE/'CityLife.ocs',engine_checkout())
    install_gameplay(source,fresh=True)
    (HERE/'evidence/build.json').write_text(json.dumps(result,indent=2)+'\n')
    print(json.dumps({k:result[k] for k in ('width','height','terrain_count','object_count')},indent=2))

if __name__=='__main__':main()

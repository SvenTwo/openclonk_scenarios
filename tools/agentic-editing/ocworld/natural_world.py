"""Continuous coast-to-mountain terrain and connected, host-clipped cave networks."""
from __future__ import annotations
import math
import random
from .model import WorldError
from .terrain import sample_profile


def _value(params,key,default,minimum=0,maximum=100000):
    value=params.get(key,default)
    if isinstance(value,bool) or not isinstance(value,(int,float)) or not math.isfinite(value) or not minimum<=value<=maximum:
        raise WorldError(f'{key} must be a finite number in {minimum}..{maximum}')
    return float(value)


def _smooth(t):
    t=max(0,min(1,t));return t*t*(3-2*t)


def _terrain(key,polygon,material,order,channel='fg'):
    points=[]
    for x,y in polygon:
        point=[round(x,4),round(y,4)]
        if not points or points[-1]!=point:points.append(point)
    if len(points)>1 and points[0]==points[-1]:points.pop()
    return {'id':key,'kind':'terrain','polygon':points,
            'material':material,'channel':channel,'operation':'paint','order':order}


def _anchor(key,x,y):
    return {'id':key,'kind':'anchor','name':key.replace('-',' ').title(),'position':[round(x,4),round(y,4)]}


def coastal_surface(params,seed):
    """X-monotone smooth silhouette with explicit shoreline and mountain anchors."""
    w=_value(params,'width',3200,400);h=_value(params,'height',1600,300)
    water=_value(params,'water_level',h*.3875,1,h-80)
    floor=_value(params,'sea_floor',h*.625,water+40,h-40)
    shore=_value(params,'shore_x',w*.25,80,w*.5)
    beach=_value(params,'beach_width',w*.075,32,w*.25)
    hills=_value(params,'hill_start',w*.3125,shore+32,w*.65)
    mountain=_value(params,'mountain_start',w*.65625,hills+80,w-200)
    peak=_value(params,'peak_y',h*.1125,40,water-80)
    rough=_value(params,'roughness',12,0,40)
    controls=[(0,floor),(shore*.30,floor+10),(shore*.65,(floor+water)*.57),
              (shore*.85,water+120*h/1600),(shore,water),
              (shore+beach*.5,water-35*h/1600),(hills,water-65*h/1600)]
    for fraction,y in [(.18,water-45*h/1600),(.42,water-140*h/1600),(.68,water-105*h/1600),(.95,water-70*h/1600)]:
        controls.append((hills+(mountain-hills)*fraction,y))
    controls += [(mountain+(.12*(w-mountain)),water-200*h/1600),
                 (mountain+(.42*(w-mountain)),peak),
                 (mountain+(.66*(w-mountain)),peak+125*h/1600),
                 (mountain+(.86*(w-mountain)),peak+70*h/1600),(w,peak+220*h/1600)]
    controls=sorted(controls)
    if any(b[0]<=a[0] for a,b in zip(controls,controls[1:])):
        raise WorldError('Coast/hill/mountain anchors must increase in X')
    rng=random.Random(f'{seed}:continuous-surface');phase=rng.uniform(0,math.tau)
    output=[]
    for (ax,ay),(bx,by) in zip(controls,controls[1:]):
        steps=max(2,math.ceil((bx-ax)/16))
        for i in range(steps):
            t=i/steps;x=ax+(bx-ax)*t
            envelope=math.sin(math.pi*t)**2
            noise=(.65*math.sin(x/71+phase)+.25*math.sin(x/23+phase*.7)+.1*math.sin(x/9+phase*1.3))
            y=ay+(by-ay)*_smooth(t)+rough*noise*envelope
            output.append([x,y])
    output.append([w,controls[-1][1]])
    return [[round(x,4),round(y,4)] for x,y in output]


def _coast(params,seed):
    surface=coastal_surface(params,seed);w=surface[-1][0];h=float(params.get('height',1600))
    shore=float(params.get('shore_x',w*.25));water=float(params.get('water_level',h*.3875))
    beach=float(params.get('beach_width',w*.075));mountain=float(params.get('mountain_start',w*.65625))
    order=int(params.get('order',10))
    result=[_terrain('sea',[[0,water],[shore,water],[shore,h],[0,h]],'Water-water',order-1),
            _terrain('earth',surface+[[w,h],[0,h]],'Earth-earth',order)]
    # One continuous sand skin tapers into soil rather than ending at a vertical biome wall.
    end=min(w,shore+beach);top=[p for p in surface if p[0]<end]+[[end,sample_profile(surface,end)]]
    lower=[]
    for x,y in reversed(top):
        depth=72*(1-_smooth((x-(shore+beach*.20))/(beach*.80)))
        lower.append([x,min(h,y+max(0,depth))])
    result.append(_terrain('coastal-sand',top+lower,'Sand-sand',order+1))
    # Rock forms a broad tapered core under the entire mountain, with a continuous
    # soil mantle supporting woodland and conifers above. No rectangular biome seam.
    start=max(0,mountain-700*w/3200)
    rock_top=[]
    for x,y in surface:
        if x<start:continue
        t=_smooth((x-start)/(800*w/3200))
        cap=(1-t)*(h-y)+t*(20+8*math.sin(x/120)**2)
        rock_top.append([x,min(h,y+cap)])
    rock_poly=[[start,h]]+rock_top+[[w,h]]
    result.append(_terrain('mountain-core',rock_poly,'Rock-rock',order+2))
    # A deep flowing stratum, not many arbitrary noise blobs.
    deep=[[x,min(h-48,max(y+120,h*.84+28*math.sin(x/270)))] for x,y in surface]
    result.append(_terrain('deep-bedrock',deep+[[w,h],[0,h]],'Rock-rock_smooth',order+3))
    if not params.get('empty',False):
        from .geology import mixed_geology
        density=_value(params,'mix_density',1,.1,3)
        result += mixed_geology(result,surface,w,h,seed,order+10,density)
    lava_depth=_value(params,'lava_depth',0,0,h*.2)
    if lava_depth:
        # A closed bottom reservoir with a granite floor and sides. The cave
        # network stays above it; no lava is introduced into the forest caves.
        rim=24
        roof=[[x,h-lava_depth+14*math.sin(x/83)+8*math.sin(x/31)] for x in range(rim,int(w-rim)+1,16)]
        roof.append([w-rim,h-lava_depth+14*math.sin((w-rim)/83)+8*math.sin((w-rim)/31)])
        reservoir=roof+[[w-rim,h-rim],[rim,h-rim]]
        result.append(_terrain('magma-shell',[[0,roof[0][1]-25]]+[[x,y-25] for x,y in roof]+[[w,roof[-1][1]-25],[w,h],[0,h]],'Granite-granite',105))
        result.append(_terrain('bottom-lava',reservoir,'Lava-lava_red',110))
        result.append(_terrain('bottom-lava-background',reservoir,'Tunnel-tunnel',110,'bg'))
    entry_x=float(params.get('entry_x',w*2050/3200))
    result += [_anchor('shoreline',shore,water),_anchor('sea-floor',shore*.2,sample_profile(surface,shore*.2)),
               _anchor('entry-surface',entry_x,sample_profile(surface,entry_x)),
               _anchor('hill-surface',w*.46,sample_profile(surface,w*.46)),
               _anchor('mountain-peak',min(surface,key=lambda p:p[1])[0],min(p[1] for p in surface))]
    return result


def _profile_from_host(host):
    if not isinstance(host,list) or len(host)<4:raise WorldError('cave-network requires an ancestor base terrain _host_polygon')
    # A coastal base is an x-monotone surface followed by two bottom corners.
    by_x={}
    for x,y in host:by_x[x]=min(y,by_x.get(x,y))
    profile=sorted([[x,y] for x,y in by_x.items()])
    if len(profile)<3:raise WorldError('cave-network needs a varying host surface profile')
    return profile


def _clip(poly,signed):
    if not poly:return []
    output=[];a=poly[-1];fa=signed(a)
    for b in poly:
        fb=signed(b)
        if (fa>=-1e-9)!=(fb>=-1e-9):
            t=fa/(fa-fb);output.append([a[0]+t*(b[0]-a[0]),a[1]+t*(b[1]-a[1])])
        if fb>=-1e-9:output.append(list(b))
        a,fa=b,fb
    clean=[]
    for p in output:
        if not clean or math.dist(clean[-1],p)>1e-6:clean.append(p)
    if len(clean)>1 and math.dist(clean[0],clean[-1])<1e-6:clean.pop()
    return clean if len(clean)>=3 else []


def _clip_underground(poly,profile,height,min_x,max_x,wall,entry_x,entry_width):
    poly=_clip(poly,lambda p:p[0]-min_x);poly=_clip(poly,lambda p:max_x-p[0]);poly=_clip(poly,lambda p:height-wall-p[1])
    if not poly:return []
    left=min(x for x,y in poly);right=max(x for x,y in poly);top=min(y for x,y in poly)
    relevant=[y for x,y in profile if left<=x<=right]+[sample_profile(profile,left),sample_profile(profile,right)]
    if top>=max(relevant)+wall:return [poly]
    pieces=[]
    for (ax,ay),(bx,by) in zip(profile,profile[1:]):
        if bx<left or ax>right:continue
        margin=0 if abs((ax+bx)/2-entry_x)<=entry_width/2 else wall
        segment=_clip(poly,lambda p:p[0]-ax);segment=_clip(segment,lambda p:bx-p[0])
        segment=_clip(segment,lambda p:p[1]-(ay+(by-ay)*(p[0]-ax)/(bx-ax)+margin))
        if segment:pieces.append(segment)
    return pieces


def _corridor(points,width,seed):
    """Smooth asymmetric stroke along a non-self-crossing centreline."""
    rng=random.Random(str(seed));samples=[]
    for a,b in zip(points,points[1:]):
        steps=max(2,math.ceil(math.dist(a,b)/24))
        for i in range(steps):
            t=i/steps;samples.append([a[0]+(b[0]-a[0])*t,a[1]+(b[1]-a[1])*t])
    samples.append(list(points[-1]));left=[];right=[]
    for i,p in enumerate(samples):
        before=samples[max(0,i-1)];after=samples[min(len(samples)-1,i+1)]
        dx,dy=after[0]-before[0],after[1]-before[1];length=math.hypot(dx,dy)
        if not length:continue
        nx,ny=-dy/length,dx/length
        radius=width*.5*(.92+.12*math.sin(i*.7)+rng.uniform(-.035,.035))
        left.append([p[0]+nx*radius,p[1]+ny*radius]);right.append([p[0]-nx*radius,p[1]-ny*radius])
    return left+list(reversed(right))


def _room(cx,floor,width,height,seed):
    rng=random.Random(str(seed));poly=[]
    for i in range(40):
        angle=math.tau*i/40
        x=cx+math.cos(angle)*width/2*(1+rng.uniform(-.035,.035))
        y=floor-height/2+math.sin(angle)*height/2*(1+rng.uniform(-.045,.045))
        if math.sin(angle)>.72:y=floor # a broad traversable garden/crystal floor
        poly.append([x,min(floor,y)])
    return poly


def _caves(params,seed):
    w=_value(params,'width',3200,400);h=_value(params,'height',1600,300)
    profile=_profile_from_host(params.get('_host_polygon'))
    sx=w/3200;sy=h/1600
    wall=_value(params,'wall_margin',32,4,100)
    min_x=_value(params,'minimum_x',850*sx,0,w-100)
    entry_x=_value(params,'entry_x',2050*sx,min_x+60,w-200)
    surface_y=sample_profile(profile,entry_x)
    entry=[entry_x,surface_y]
    rooms=params.get('rooms',[
        {'id':'garden','x':1450*sx,'floor':1060*sy,'width':540*sx,'height':240*sy},
        {'id':'crystal','x':2500*sx,'floor':1120*sy,'width':500*sx,'height':240*sy},
        {'id':'vault','x':2200*sx,'floor':1400*sy,'width':560*sx,'height':240*sy},
    ])
    if not isinstance(rooms,list) or not 3<=len(rooms)<=12 or any(not isinstance(r,dict) for r in rooms):
        raise WorldError('cave-network rooms must contain 3..12 room descriptions')
    by_id={r.get('id'):r for r in rooms}
    if len(by_id)!=len(rooms) or not {'garden','crystal','vault'}<=set(by_id):
        raise WorldError('cave-network rooms require unique garden, crystal and vault anchors')
    for room in rooms:
        for key,maximum in [('x',w),('floor',h-wall),('width',w),('height',h)]:
            _value(room,key,None,1,maximum)
        if room['floor']-room['height']<0:raise WorldError('Cave room extends above world bounds')
    def centre(key):
        room=by_id[key];return [room['x'],room['floor']-room['height']/2]
    fork=[2160*sx,max(surface_y+180*sy,740*sy)]
    garden=centre('garden');crystal=centre('crystal');vault=centre('vault')
    paths=[('entrance',[[entry_x-44*sx,sample_profile(profile,entry_x-44*sx)-12*sy],
                         [entry_x+36*sx,surface_y+70*sy],fork],76*sx),
           ('garden-passage',[fork,[1960*sx,810*sy],[1740*sx,900*sy],garden],76*sx),
           ('crystal-passage',[fork,[2290*sx,830*sy],crystal],80*sx),
           ('garden-descent',[garden,[1650*sx,1080*sy],[1810*sx,1180*sy],vault],72*sx),
           ('crystal-descent',[crystal,[2470*sx,1190*sy],[2380*sx,1270*sy],vault],72*sx)]
    shapes=[(r['id']+'-chamber',_room(r['x'],r['floor'],r['width'],r['height'],f'{seed}:{r["id"]}')) for r in rooms]
    shapes += [(key,_corridor(points,max(48,width),f'{seed}:{key}')) for key,points,width in paths]
    result=[];order=int(params.get('order',100))
    for key,polygon in shapes:
        pieces=_clip_underground(polygon,profile,h,min_x,w-wall,wall,entry_x,180*sx)
        if not pieces:raise WorldError(f'Cave feature {key} has no space inside host terrain')
        for i,piece in enumerate(pieces):
            suffix=f'-{i}' if len(pieces)>1 else ''
            result.append(_terrain(key+suffix,piece,'Tunnel-tunnel',order))
            result.append(_terrain(key+suffix+'-background',piece,'Tunnel-tunnel',order,'bg'))
    result.append(_anchor('entry',*entry))
    for room in rooms:
        result.append(_anchor(room['id']+'-floor',room['x'],room['floor']))
    # Soil beneath the garden is explicit local geology, avoiding procedural
    # mushroom terraforming. It lies below its broad floor, not across the cave air.
    garden_room=by_id['garden'];gx= garden_room['x'];gf=garden_room['floor'];gw=garden_room['width']*.28
    result.append(_terrain('garden-soil',[[gx-gw,gf],[gx+gw,gf],[gx+gw*.8,gf+36*sy],[gx-gw*.8,gf+36*sy]],'Earth-earth',order-1))
    return result


def natural_recipe(kind,params,seed):
    if kind=='coastal-landscape':return _coast(params,seed)
    if kind=='cave-network':return _caves(params,seed)
    raise WorldError(f'Unknown natural world recipe {kind}')

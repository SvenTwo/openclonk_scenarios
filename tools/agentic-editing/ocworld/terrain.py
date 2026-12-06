"""Seeded terrain geometry and material sampling, independent of engine/compiler code."""
import math
import random


def profile(kind, width, height, params, seed):
    flat = bool(params.get('flat', False))
    base = float(params.get('surface_y', height * (.5 if kind == 'mountain' else .35)))
    if flat:
        return [[0, max(0,min(height-1,base))], [width,max(0,min(height-1,base))]]
    rng = random.Random(f'{seed}:profile')
    phase = rng.uniform(0,math.tau)
    steps = max(16,min(96,math.ceil(width/18)))
    result=[]
    for i in range(steps+1):
        t=i/steps
        if kind=='mountain':
            anchors=[(0,.65),(.16,.42),(.31,.24),(.47,.025),(.58,.15),(.72,.31),(.85,.39),(1,.66)]
            for (a,ay),(b,by) in zip(anchors,anchors[1:]):
                if a<=t<=b:
                    y=height*(ay+(by-ay)*(t-a)/(b-a));break
            y += math.sin(math.pi*t)*(height*.035*math.sin(phase+t*math.tau*7)+rng.uniform(-height*.018,height*.018))
        else:
            amplitude=float(params.get('roughness',min(26,height*.065)))
            y=base+amplitude*math.sin(math.pi*t)*(math.sin(phase+t*math.tau*3)+.3*math.sin(phase*.7+t*math.tau*8))
        result.append([round(width*t,4),round(max(0,min(height-1,y)),4)])
    return result


def ground_polygon(surface,width,height):
    return surface+[[width,height],[0,height]]


def sample_profile(surface,x):
    for (ax,ay),(bx,by) in zip(surface,surface[1:]):
        if ax<=x<=bx:
            return ay+(by-ay)*(x-ax)/(bx-ax)
    return surface[0][1] if x<surface[0][0] else surface[-1][1]


def ceiling_under(surface,left,right):
    return max([sample_profile(surface,left),sample_profile(surface,right)]+[y for x,y in surface if left<x<right])


def blob(cx,cy,rx,ry,rng,vertices=12):
    return [[round(cx+rx*math.cos(i*math.tau/vertices)*rng.uniform(.7,1),4),
             round(cy+ry*math.sin(i*math.tau/vertices)*rng.uniform(.7,1),4)] for i in range(vertices)]


def interior_patch(surface,width,height,seed,index,rx_range,ry_range):
    """Bounding box is wholly below the upper profile: every blob edge stays in its host."""
    rng=random.Random(f'{seed}:patch:{index}')
    for _ in range(40):
        rx=min(width*.24,rng.uniform(*rx_range));ry=min(height*.18,rng.uniform(*ry_range))
        if width<=2*rx+4:continue
        cx=rng.uniform(rx+2,width-rx-2)
        top=ceiling_under(surface,cx-rx,cx+rx)+ry+2
        bottom=height-ry-2
        if bottom<=top:continue
        return blob(cx,rng.uniform(top,bottom),rx,ry,rng)
    return None


def inside(x,y,polygon):
    hit=False
    for (ax,ay),(bx,by) in zip(polygon,polygon[1:]+polygon[:1]):
        if (ay>y)!=(by>y) and x<(bx-ax)*(y-ay)/(by-ay)+ax:hit=not hit
    return hit


def contains_polygon(host,candidate):
    """Conservative containment for simple polygons: inside vertices, no boundary crossings."""
    if not all(inside(x,y,host) for x,y in candidate):return False
    def cross(a,b,c):
        return (b[0]-a[0])*(c[1]-a[1])-(b[1]-a[1])*(c[0]-a[0])
    for a,b in zip(candidate,candidate[1:]+candidate[:1]):
        for c,d in zip(host,host[1:]+host[:1]):
            if cross(a,b,c)*cross(a,b,d)<-1e-9 and cross(c,d,a)*cross(c,d,b)<-1e-9:
                return False
    return True


def flatten_terrain(world):
    terrain=[]
    objects=[]
    def visit(nodes,ox=0,oy=0,enabled=True):
        for node in nodes:
            x=ox+node.get('x',0);y=oy+node.get('y',0)
            active=enabled and node.get('export',True)
            if node.get('kind')=='terrain' and active and node.get('channel','fg')=='fg':
                terrain.append((node.get('order',0),node['id'],node,[[px+x,py+y] for px,py in node['polygon']],x,y))
            if node.get('kind')=='object' and enabled:objects.append((node,x,y))
            visit(node.get('children',[]),x,y,active)
    visit(world.get('nodes',[]))
    terrain.sort(key=lambda item:(item[0],item[1]))
    return terrain,objects


def material_at(terrain,x,y,zoom=1):
    # Exactly match compiler pixel-center coverage; placement reacts to exported raster.
    x=(math.floor(x/zoom)+.5)*zoom;y=(math.floor(y/zoom)+.5)*zoom
    material='Sky'
    for _,_,node,polygon,ox,oy in terrain:
        if inside(x,y,polygon) and not any(inside(x-ox,y-oy,hole) for hole in node.get('holes',[])):
            material=node.get('material','Sky') if node.get('operation','paint')=='paint' else 'Sky'
    return material


def is_solid(material):
    return material.split('-')[0] not in ('Sky','Tunnel','Water','Oil','Acid','Lava','DuroLava')


def polygon_is_simple(polygon):
    """Reject nonadjacent edge intersections; generated ribbons should always pass."""
    def cross(a,b,c):
        return (b[0]-a[0])*(c[1]-a[1])-(b[1]-a[1])*(c[0]-a[0])
    edges=list(zip(polygon,polygon[1:]+polygon[:1]))
    for i,(a,b) in enumerate(edges):
        if a==b:return False
        for j in range(i+1,len(edges)):
            if j==i+1 or (i==0 and j==len(edges)-1):continue
            c,d=edges[j]
            if cross(a,b,c)*cross(a,b,d)<0 and cross(c,d,a)*cross(c,d,b)<0:return False
    return True


def ribbon_polygon(path, thickness, seed='ribbon', taper=True):
    """Stroke a longitudinally monotone path with a non-self-intersecting organic ribbon.

    Thickness is the full transverse width (not radius). Points may bend but cannot
    backtrack along the first-to-last axis. This deliberate restriction avoids offset
    intersections at hairpins. Split a U-turn into separate ribbons or author its polygon.
    """
    if not isinstance(path,list) or len(path)<2 or len(path)>1024:
        raise ValueError('Ribbon path requires2..1024 points')
    if not isinstance(thickness,(int,float)) or not math.isfinite(thickness) or thickness<=0:
        raise ValueError('Ribbon thickness must be positive and finite')
    for p in path:
        if not isinstance(p,list) or len(p)!=2 or not all(isinstance(v,(int,float)) and math.isfinite(v) for v in p):
            raise ValueError('Ribbon path points must be finite [x,y]')
    dense=[]
    for start,end in zip(path,path[1:]):
        steps=max(1,math.ceil(math.dist(start,end)/8))
        if len(dense)+steps>2048:raise ValueError('Ribbon path exceeds2048 sampled points')
        dense.extend([[start[0]+(end[0]-start[0])*i/steps,start[1]+(end[1]-start[1])*i/steps] for i in range(steps)])
    path=dense+[path[-1]]
    ax,ay=path[0];bx,by=path[-1];length=math.hypot(bx-ax,by-ay)
    if length<.001:raise ValueError('Ribbon endpoints must differ')
    ux,uy=(bx-ax)/length,(by-ay)/length
    projected=[[(x-ax)*ux+(y-ay)*uy,-(x-ax)*uy+(y-ay)*ux] for x,y in path]
    if any(right[0]-left[0]<.0001 for left,right in zip(projected,projected[1:])):
        raise ValueError('Ribbon path backtracks; split hairpins into separate polygons')
    rng=random.Random(str(seed));phase=rng.uniform(0,math.tau)
    upper=[];lower=[]
    for x,y in projected:
        t=x/length
        envelope=(.24+.76*max(0,math.sin(math.pi*t))**.45) if taper else 1
        half=thickness*.5*envelope*(.72+.28*math.sin(t*math.tau*2.3+phase)+.18*math.sin(t*math.tau*5.1+phase*.7))
        for output,side in ((upper,-1),(lower,1)):
            yy=y+side*half
            output.append([round(ax+x*ux-yy*uy,4),round(ay+x*uy+yy*ux,4)])
    polygon=upper+list(reversed(lower))
    if not polygon_is_simple(polygon):raise ValueError('Ribbon self-intersection; reduce thickness or simplify path')
    return polygon


def _range(value,name):
    values=value if isinstance(value,(list,tuple)) else [value,value]
    if len(values)!=2 or not all(isinstance(v,(int,float)) and math.isfinite(v) and v>0 for v in values) or values[0]>values[1]:
        raise ValueError(f'{name} must be positive number or [minimum,maximum]')
    return values


def seeded_vein(width,height,seed,index,length=(110,250),thickness=(12,26),bend=.2,host=None,attempts=100):
    """A tapered curved mineral seam, wholly inside bounds and optional host polygon."""
    lengths=_range(length,'length');widths=_range(thickness,'thickness')
    if not isinstance(bend,(int,float)) or not math.isfinite(bend) or not 0<=bend<=.6:
        raise ValueError('bend must be in0..0.6')
    rng=random.Random(f'{seed}:ribbon:{index}')
    for attempt in range(attempts):
        extent=min(rng.uniform(*lengths),max(width,height)*.85)
        full_width=min(rng.uniform(*widths),min(width,height)*.3)
        if extent<8 or full_width<1:return None
        amplitude=min(extent*bend,height*.27)
        phase=rng.uniform(0,math.tau);frequency=rng.uniform(1.15,1.85)
        steps=max(24,min(100,math.ceil(extent/6)))
        path=[]
        for i in range(steps+1):
            t=i/steps
            wave=math.sin(math.pi*t)*(math.sin(t*math.tau*frequency+phase)+.22*math.sin(t*math.tau*3.7+phase))
            path.append([extent*t,amplitude*wave])
        polygon=ribbon_polygon(path,full_width,f'{seed}:{index}:{attempt}')
        max_angle=min(65,math.degrees(math.atan2(height*.6,extent)))
        angle=math.radians(rng.uniform(-max_angle,max_angle));ca,sa=math.cos(angle),math.sin(angle)
        rotated=[[x*ca-y*sa,x*sa+y*ca] for x,y in polygon]
        left=min(x for x,y in rotated);right=max(x for x,y in rotated)
        top=min(y for x,y in rotated);bottom=max(y for x,y in rotated)
        if right-left>width-4 or bottom-top>height-4:continue
        dx=rng.uniform(2,width-(right-left)-2)-left
        dy=rng.uniform(2,height-(bottom-top)-2)-top
        candidate=[[round(x+dx,4),round(y+dy,4)] for x,y in rotated]
        if host and not contains_polygon(host,candidate):continue
        return candidate
    return None


def interior_vein(surface,width,height,seed,index,length=(100,230),thickness=(10,25),bend=.22):
    return seeded_vein(width,height,seed,index,length,thickness,bend,ground_polygon(surface,width,height))

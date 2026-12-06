"""Deterministic multiscale material intermixing, emitted as editable polygons."""
import math
import random
from .terrain import inside, sample_profile


def mixed_geology(base, surface, width, height, seed, order=20, density=1):
    """Overlay lobed, overlapping patches, clipped conservatively to original host.

    Broad lenses, medium clusters and small inclusions mimic the repeated masked
    DrawMaterial passes in GoldRush/IronPeak. Base geology remains authoritative;
    no pass can fill sky/water or cross into another host merely due to its radius.
    """
    if isinstance(density,bool) or not isinstance(density,(int,float)) or not math.isfinite(density) or not .1<=density<=3:
        raise ValueError('mix_density must be finite and within 0.1..3')
    if width*height*density>100000000:
        raise ValueError('Material mixing region exceeds bounded detailing area')
    hosts=sorted([n for n in base if n.get('kind')=='terrain' and n.get('channel','fg')=='fg'],key=lambda n:(n['order'],n['id']),reverse=True)
    bounds=[(n,min(x for x,y in n['polygon']),max(x for x,y in n['polygon']),min(y for x,y in n['polygon']),max(y for x,y in n['polygon'])) for n in hosts]
    def host_at(x,y):
        for n,l,r,t,b in bounds:
            if l<=x<=r and t<=y<=b and inside(x,y,n['polygon']):return n['material'].split('-')[0]
        return 'Sky'
    palettes={
        'Earth':['Earth-earth_root','Earth-earth_spongy','Earth-earth_root','Earth-earth_spongy','Rock-rock','Rock-rock_smooth','Earth-earth'],
        'Rock':['Rock-rock','Rock-rock_smooth','Granite-granite','Rock-rock_smooth','Earth-earth_root','Granite-granite','Earth-earth_spongy'],
        'Sand':['SandDry-sand','Earth-earth_root','Sand-sand'],
    }
    output=[]
    # Pass size changes rather than increasing only the number of tiny speckles.
    for level,(spacing,rx,ry) in enumerate([(180,160,95),(100,83,52),(125,30,22)]):
        step=spacing/math.sqrt(density)
        for row in range(math.ceil(height/step)):
            for col in range(math.ceil(width/step)):
                key=f'mix-{level}-{row}-{col}'
                rng=random.Random(f'{seed}:{key}')
                cx=(col+rng.uniform(.08,.92))*step;cy=(row+rng.uniform(.08,.92))*step
                host=host_at(cx,cy)
                if host not in palettes or cy<sample_profile(surface,cx)+14:continue
                material=rng.choice(palettes[host])
                if level==2 and host=='Earth':material=rng.choice(['Rock-rock','Rock-rock_smooth','Earth-earth_root','Earth-earth_spongy'])
                if level==2 and host=='Rock':material=rng.choice(['Granite-granite','Rock-rock','Earth-earth'])
                xr=rx*rng.uniform(.65,1.3);yr=ry*rng.uniform(.65,1.3)
                if host=='Sand':xr*=.55;yr=min(yr,18)
                angle=rng.uniform(-.7,.7);ca,sa=math.cos(angle),math.sin(angle)
                phases=[rng.uniform(0,math.tau) for _ in range(3)]
                points=[]
                for i in range(28):
                    a=math.tau*i/28
                    radius=1+.24*math.sin(3*a+phases[0])+.16*math.sin(5*a+phases[1])+.09*math.sin(9*a+phases[2])
                    x=xr*radius*math.cos(a);y=yr*radius*math.sin(a)
                    points.append([x*ca-y*sa,x*sa+y*ca])
                # Shrink around the seeded centre near host edges; check midpoints
                # as well as vertices so thin sand/soil skins are not punctured.
                for scale in (1,.72,.48,.3):
                    poly=[[round(cx+x*scale,4),round(cy+y*scale,4)] for x,y in points]
                    probes=poly+[[ (a[0]+b[0])/2,(a[1]+b[1])/2] for a,b in zip(poly,poly[1:]+poly[:1])]
                    if all(2<=x<=width-2 and 2<=y<=height-2 and y>=sample_profile(surface,x)+10 and host_at(x,y)==host for x,y in probes):break
                else:continue
                output.append({'id':key,'kind':'terrain','polygon':poly,'material':material,'order':order+level,'channel':'fg','operation':'paint'})
    return output

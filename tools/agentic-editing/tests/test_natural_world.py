import collections
import math
import unittest
from ocworld.natural_world import natural_recipe, coastal_surface
from ocworld.terrain import inside, sample_profile
from ocworld.model import WorldError


class NaturalWorldTests(unittest.TestCase):
    def setUp(self):
        self.params={'width':3200,'height':1600,'water_level':620,'sea_floor':1000,'shore_x':800,
                     'beach_width':240,'hill_start':1000,'mountain_start':2100,'peak_y':180}
        self.coast=natural_recipe('coastal-landscape',self.params,'coast-to-ridge')
        self.host=next(n['polygon'] for n in self.coast if n['id']=='earth')
        self.caves=natural_recipe('cave-network',{**self.params,'_host_polygon':self.host},'caverns')

    def test_continuous_surface_and_exact_shore(self):
        surface=coastal_surface(self.params,'coast-to-ridge')
        self.assertEqual(surface[0],[0,1000])
        self.assertAlmostEqual(sample_profile(surface,800),620)
        self.assertTrue(all(b[0]>a[0] for a,b in zip(surface,surface[1:])))
        self.assertLess(max(abs(b[1]-a[1]) for a,b in zip(surface,surface[1:])),60)
        self.assertGreater(sample_profile(surface,1000),420+40) # spawn clearance
        self.assertLess(min(y for x,y in surface if x>2100),250)
        self.assertEqual(self.coast,natural_recipe('coastal-landscape',self.params,'coast-to-ridge'))
        self.assertGreater(sum(n['kind']=='terrain' for n in self.coast),150)

    def test_sea_has_floor_and_shore_does_not_flood_land(self):
        def material(x,y):
            result='Sky'
            for n in sorted((n for n in self.coast if n['kind']=='terrain'),key=lambda n:(n['order'],n['id'])):
                if inside(x,y,n['polygon']):result=n['material']
            return result
        self.assertEqual(material(100,700),'Water-water')
        self.assertNotEqual(material(100,1100),'Water-water')
        self.assertNotEqual(material(1000,700),'Water-water')
        self.assertEqual(material(1000,420),'Sky')

    def test_caves_host_clipped_dry_and_floor_anchors(self):
        surface=coastal_surface(self.params,'coast-to-ridge')
        fg=[n for n in self.caves if n['kind']=='terrain' and n['material']=='Tunnel-tunnel' and n['channel']=='fg']
        self.assertLess(len(fg),80)
        for node in fg:
            for x,y in node['polygon']:
                self.assertGreaterEqual(x,850-1e-3)
                self.assertGreaterEqual(y,sample_profile(surface,x)-1e-3)
                self.assertLessEqual(y,1568+1e-3)
        anchors={n['id']:n['position'] for n in self.caves if n['kind']=='anchor'}
        self.assertEqual(anchors['garden-floor'],[1450,1060])
        self.assertEqual(anchors['crystal-floor'],[2500,1120])
        self.assertEqual(anchors['vault-floor'],[2200,1400])
        self.assertAlmostEqual(anchors['entry'][1],sample_profile(surface,2050),places=3)
        self.assertEqual(self.caves,natural_recipe('cave-network',{**self.params,'_host_polygon':self.host},'caverns'))

    def test_rasterized_cave_network_connects_rooms_and_surface_entry(self):
        # A coarse16px raster still preserves channels whose requested width>=48.
        zoom=16;mw=200;mh=100;cells=set()
        foreground=[n for n in self.caves if n['kind']=='terrain' and n['channel']=='fg' and n['material']=='Tunnel-tunnel']
        for n in foreground:
            p=n['polygon']
            for my in range(max(0,int(min(y for x,y in p)//zoom)),min(mh,math.ceil(max(y for x,y in p)/zoom))):
                for mx in range(max(0,int(min(x for x,y in p)//zoom)),min(mw,math.ceil(max(x for x,y in p)/zoom))):
                    if inside((mx+.5)*zoom,(my+.5)*zoom,p):cells.add((mx,my))
        start=(1450//zoom,940//zoom)
        self.assertIn(start,cells)
        seen={start};pending=collections.deque([start])
        while pending:
            x,y=pending.popleft()
            for p in ((x-1,y),(x+1,y),(x,y-1),(x,y+1)):
                if p in cells and p not in seen:seen.add(p);pending.append(p)
        for x,y in [(2500,1000),(2200,1280)]:self.assertIn((x//zoom,y//zoom),seen)
        self.assertEqual(len(seen),len(cells),'No isolated tunnel fragments')
        surface=coastal_surface(self.params,'coast-to-ridge')
        self.assertTrue(any(abs((x+.5)*zoom-2050)<100 and (y-.5)*zoom<sample_profile(surface,(x+.5)*zoom)
                            for x,y in seen),'Entrance must touch surface sky')

    def test_missing_host_rejected(self):
        with self.assertRaisesRegex(WorldError,'host_polygon'):
            natural_recipe('cave-network',self.params,'seed')


if __name__=='__main__':unittest.main()

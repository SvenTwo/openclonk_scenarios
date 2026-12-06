import unittest
from collections import Counter
from ocworld.geology import mixed_geology
from ocworld.terrain import inside, polygon_is_simple, ribbon_polygon
from ocworld.natural_world import natural_recipe


class GeologyTests(unittest.TestCase):
    def test_dense_multiscale_mix_retains_host_and_is_repeatable(self):
        base=[{'id':'earth','kind':'terrain','polygon':[[0,100],[800,100],[800,600],[0,600]],'material':'Earth-earth','order':10}]
        a=mixed_geology(base,[[0,100],[800,100]],800,600,'goldrush')
        self.assertEqual(a,mixed_geology(base,[[0,100],[800,100]],800,600,'goldrush'))
        self.assertGreater(len(a),55)
        materials={n['material'] for n in a}
        self.assertTrue({'Earth-earth_root','Earth-earth_spongy','Rock-rock','Rock-rock_smooth'}<=materials)
        self.assertEqual({n['order'] for n in a},{20,21,22})
        for n in a:
            self.assertTrue(polygon_is_simple(n['polygon']))
            self.assertTrue(all(0<x<800 and 110<=y<600 for x,y in n['polygon']))
        # Each large interior window must contain multiple final textures, not
        # merely a catalogue of patches concentrated in one corner.
        for x0 in (0,400):
            seen=Counter()
            for y in range(150,550,20):
                for x in range(x0+20,x0+380,20):
                    mat='Earth-earth'
                    for n in a:
                        if inside(x,y,n['polygon']):mat=n['material']
                    seen[mat]+=1
            self.assertGreaterEqual(len(seen),4)
            self.assertLess(seen['Earth-earth']/sum(seen.values()),.7)

    def test_rock_includes_granite_and_both_textures(self):
        base=[{'id':'rock','kind':'terrain','polygon':[[0,0],[800,0],[800,600],[0,600]],'material':'Rock-rock','order':10}]
        nodes=mixed_geology(base,[[0,0],[800,0]],800,600,'ironpeak')
        self.assertTrue({'Granite-granite','Rock-rock','Rock-rock_smooth','Earth-earth_root'}<={n['material'] for n in nodes})
        for bad in (0,-1,float('nan'),4):
            with self.assertRaises(ValueError):mixed_geology(base,[[0,0],[800,0]],800,600,'s',density=bad)

    def test_lava_is_bounded_below_caves_and_opt_in(self):
        plain=natural_recipe('coastal-landscape',{'empty':True},'s')
        self.assertFalse(any(n.get('material')=='Lava-lava_red' for n in plain))
        lava=natural_recipe('coastal-landscape',{'empty':True,'lava_depth':120},'s')
        basin=next(n for n in lava if n['id']=='bottom-lava')
        self.assertTrue(all(0<x<3200 and 1455<y<1600 for x,y in basin['polygon']))
        self.assertEqual(basin['order'],110)
        self.assertTrue(polygon_is_simple(basin['polygon']))

    def test_seam_has_thick_lobes_and_thin_necks(self):
        p=ribbon_polygon([[0,0],[240,0]],40,'variance')
        n=len(p)//2
        widths=[abs(a[1]-b[1]) for a,b in zip(p[:n],reversed(p[n:]))][5:-5]
        self.assertGreater(max(widths)/min(widths),2)

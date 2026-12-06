import copy
import unittest
from ocworld.terrain import seeded_vein,ribbon_polygon,polygon_is_simple,contains_polygon,inside
from ocworld.generation import _recipe,detail_world,generator_version
from ocworld.sync import synchronize
from ocworld.model import index_nodes

class VeinTests(unittest.TestCase):
    def test_seeded_veins_are_bent_simple_and_contained(self):
        host=[[10,30],[490,30],[490,280],[10,280]]
        for i in range(8):
            polygon=seeded_vein(500,300,'coast',i,[160,400],[14,32],.25,host)
            self.assertIsNotNone(polygon)
            self.assertEqual(polygon,seeded_vein(500,300,'coast',i,[160,400],[14,32],.25,host))
            self.assertTrue(polygon_is_simple(polygon));self.assertTrue(contains_polygon(host,polygon))
            self.assertGreater(len(polygon),40)
            # Centerline has substantial changes of direction; not an ellipse/straight bar.
            half=len(polygon)//2
            centers=[[(a+b)/2 for a,b in zip(polygon[j],polygon[-1-j])] for j in range(half)]
            direction=[centers[-1][k]-centers[0][k] for k in (0,1)]
            length=sum(v*v for v in direction)**.5
            offsets=[abs(direction[0]*(p[1]-centers[0][1])-direction[1]*(p[0]-centers[0][0]))/length for p in centers]
            self.assertGreater(max(offsets),15)
    def test_explicit_path_is_reusable_for_corridors(self):
        polygon=ribbon_polygon([[20,80],[90,35],[180,100],[270,70]],24,'corridor')
        self.assertTrue(polygon_is_simple(polygon))
        self.assertTrue(inside(180,100,polygon))
        with self.assertRaisesRegex(ValueError,'backtracks'):
            ribbon_polygon([[0,0],[100,20],[50,30],[120,40]],20)
    def test_generator_materials_and_stable_count(self):
        p={'width':500,'height':300,'count':8,'length':[160,400],'thickness':[14,32],'bend':.25}
        one=_recipe('veins',p,'w');two=_recipe('veins',{**p,'count':4},'w')
        self.assertEqual(one[:4],two)
        self.assertEqual({n['material'] for n in one},{'Ore-ore','Firestone-firestone','Coal-coal','Gold-gold'})
        self.assertTrue(all(n['order']==50 for n in one))
    def test_explicit_path_must_stay_in_host(self):
        p={'width':300,'height':200,'paths':[[[20,80],[90,40],[180,100],[270,70]]],'thickness':20}
        self.assertEqual(len(_recipe('veins',p,'s')),1)
        with self.assertRaisesRegex(ValueError,'host'):
            _recipe('veins',{**p,'host_polygon':[[0,0],[50,0],[50,200],[0,200]]},'s')
    def test_ancestor_host_and_override_survive_repeat(self):
        world={'version':1,'id':'w','width':600,'height':400,'map_zoom':4,'nodes':[
            {'id':'rock','kind':'region','generator':'mountain','params':{'width':600,'height':400,'empty':True},'children':[
                {'id':'seams','kind':'region','generator':'veins','params':{'width':600,'height':400,'count':4}}]}]}
        first,_=synchronize(world);second,report=synchronize(world,first)
        self.assertEqual(first,second);self.assertEqual(report['regenerated'],[])
        nodes=index_nodes(first);host=nodes['rock/rock']['polygon']
        for seam in nodes['seams']['children']:self.assertTrue(contains_polygon(host,seam['polygon']))
        modified=copy.deepcopy(first);nodes=index_nodes(modified)
        seam=nodes['seams']['children'][0];seam['material']='Gold-gold';seam['pinned']=True
        nodes['seams']['params']['count']=8
        next_world=detail_world(modified,first)
        self.assertEqual(index_nodes(next_world)[seam['id']]['material'],'Gold-gold')
    def test_versions_only_changed_recipes(self):
        self.assertEqual(generator_version('mountain'),6)
        self.assertEqual(generator_version('earth'),6)
        self.assertEqual(generator_version('cave'),6)
        self.assertEqual(generator_version('beach'),5)
        self.assertEqual(generator_version('ecosystem'),5)
        self.assertEqual(generator_version('agent'),1)

if __name__=='__main__':unittest.main()

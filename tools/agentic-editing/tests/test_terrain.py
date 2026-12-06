import copy
import unittest
from ocworld.generation import _recipe, detail_world, generation_input, generator_version
from ocworld.model import index_nodes
from ocworld.terrain import contains_polygon, flatten_terrain, material_at, is_solid

class NaturalTerrainTests(unittest.TestCase):
    def test_natural_defaults_are_seeded_detailed_and_contained(self):
        for kind in ('mountain','beach','earth'):
            a=_recipe(kind,{'width':600,'height':400},'seed')
            self.assertEqual(a,_recipe(kind,{'width':600,'height':400},'seed'))
            self.assertGreater(len(a[0]['polygon']),15)
            patches=[n for n in a if n.get('kind')=='terrain'][1:]
            self.assertGreater(len(patches),10)
            self.assertGreater(len({n['material'] for n in patches}),3)
            for patch in patches:
                self.assertTrue(contains_polygon(a[0]['polygon'],patch['polygon']),patch['id'])
    def test_flat_empty_independent(self):
        for kind in ('mountain','beach','earth'):
            flat=_recipe(kind,{'flat':True},'s')
            self.assertEqual(len(flat[0]['polygon']),4)
            self.assertGreater(len(flat),1)
            empty=_recipe(kind,{'empty':True},'s')
            self.assertEqual(len(empty),1)
            self.assertGreater(len(empty[0]['polygon']),4)
            both=_recipe(kind,{'flat':True,'empty':True},'s')
            self.assertEqual(len(both),1);self.assertEqual(len(both[0]['polygon']),4)
        self.assertEqual(_recipe('palms',{'empty':True},'s'),[])
    def test_cave_veins_are_large_irregular_inside_roof_and_host(self):
        host=[[80,0],[240,0],[240,120],[80,120]]
        nodes=_recipe('cave',{'width':240,'height':120,'roof':36,'_host_polygon':host},'s')
        veins=[n for n in nodes if n.get('material')=='Gold-gold']
        self.assertEqual(len(veins),3)
        for vein in veins:
            polygon=vein['polygon'];xs=[p[0] for p in polygon];ys=[p[1] for p in polygon]
            self.assertGreater(max(xs)-min(xs),25)
            self.assertGreater(len(polygon),8)
            self.assertGreaterEqual(min(ys),0);self.assertLess(max(ys),36)
            self.assertTrue(contains_polygon(host,polygon))
    def test_cave_has_tapered_ends_and_large_ceiling_relief(self):
        p={'width':360,'height':100,'roof':24}
        polygon=_recipe('cave',p,'cave')[0]['polygon']
        self.assertEqual(polygon,_recipe('cave',p,'cave')[0]['polygon'])
        half=len(polygon)//2;upper=polygon[:half];lower=list(reversed(polygon[half:]))
        gaps=[b[1]-a[1] for a,b in zip(upper,lower)]
        self.assertLess(gaps[0],max(gaps)*.7)
        self.assertLess(gaps[-1],max(gaps)*.7)
        self.assertGreater(max(y for x,y in upper)-min(y for x,y in upper),20)
        self.assertTrue(all(gap>0 for gap in gaps))
        self.assertEqual(len(_recipe('cave',dict(p,flat=True),'cave')[0]['polygon']),4)

    def test_generated_surface_objects_follow_final_dunes_but_authored_objects_stay(self):
        world={'version':1,'id':'w','width':600,'height':400,'map_zoom':4,'nodes':[
            {'id':'beach','kind':'region','generator':'beach','params':{'width':600,'height':400,'surface_y':200}},
            {'id':'palms','kind':'region','generator':'palms','params':{'width':600,'surface_y':200,'count':5},'depends_on':['beach']},
            {'id':'authored','kind':'object','definition':'Chest','anchor':'bottom','position':[40,150]}]}
        result=detail_world(world);terrain,_=flatten_terrain(result)
        for node in index_nodes(result)['palms']['children']:
            self.assertTrue(node['export']);x,y=node['position']
            self.assertTrue(is_solid(material_at(terrain,x,y,4)))
            self.assertFalse(is_solid(material_at(terrain,x,y-4,4)))
        self.assertEqual(index_nodes(result)['authored']['position'],[40,150])
        self.assertEqual(result,detail_world(result,result))
    def test_buried_resources_only_export_in_final_earth(self):
        world={'version':1,'id':'w','width':400,'height':300,'map_zoom':4,'nodes':[
          {'id':'soil','kind':'region','generator':'earth','params':{'width':400,'height':300,'surface_y':70}},
          {'id':'cut','kind':'terrain','material':'Tunnel-tunnel','order':200,'polygon':[[0,150],[400,150],[400,300],[0,300]]}]}
        result=detail_world(world);terrain,_=flatten_terrain(result)
        buried=[n for n in index_nodes(result)['soil']['children'] if n.get('_placement',{}).get('mode')=='buried']
        self.assertTrue(buried)
        self.assertTrue(any(not n['export'] for n in buried))
        for node in buried:
            if node['export']:
                self.assertIn(material_at(terrain,*[round(v) for v in node['position']],4).split('-')[0],node['_placement']['allowed'])
    def test_legacy_accepted_agent_migrates_without_regeneration(self):
        world={'version':1,'id':'w','width':400,'height':300,'map_zoom':4,'nodes':[
          {'id':'agent','kind':'region','generator':'agent','intent':'Ore vein','children':[]}]}
        node=world['nodes'][0];oldhash=generation_input(world,node,version=2)[2]
        node.update(resolved=True,_generation={'version':2,'input_hash':oldhash,'accepted_hash':oldhash})
        result=detail_world(world)
        self.assertTrue(result['nodes'][0]['resolved'])
        self.assertEqual(result['nodes'][0]['_generation']['version'],1)
        self.assertEqual(generator_version('mountain'),6)

if __name__=='__main__':unittest.main()

class FoundationAndBoundaryTests(unittest.TestCase):
    def test_tiny_cave_stays_in_bounds(self):
        result=_recipe('cave',{'width':40,'height':10,'roof':9},'small')
        for node in result:
            for x,y in node['polygon']:
                self.assertTrue(0<=x<=40 and 0<=y<=10)
        cavity=result[0]['polygon'];half=len(cavity)//2
        self.assertLess(max(y for x,y in cavity[:half]),min(y for x,y in cavity[half:]))
    def test_vehicle_materials_are_solid(self):
        self.assertTrue(is_solid('Vehicle-none'));self.assertTrue(is_solid('HalfVehicle-none'))
    def test_cabin_foundation_support_and_repeat(self):
        from ocworld.sync import synchronize
        world={'version':1,'id':'w','width':600,'height':400,'map_zoom':4,'nodes':[
            {'id':'beach','kind':'region','generator':'beach','params':{'width':600,'height':400,'surface_y':200}},
            {'id':'village','kind':'region','generator':'village','params':{'width':600,'surface_y':200,'count':1,'positions':[300]},'depends_on':['beach']}]}
        first,_=synchronize(world);second,report=synchronize(world,first)
        self.assertEqual(first,second);self.assertEqual(report['changed'],[])
        nodes=index_nodes(first);cabin=nodes['village/instance-0']
        self.assertTrue(cabin['export']);self.assertIn('village/foundation-instance-0',nodes)
        terrain,_=flatten_terrain(first);x,y=cabin['position']
        for dx in cabin['_placement']['support_offsets']:
            self.assertTrue(is_solid(material_at(terrain,round(x)+dx,y,4)))
            self.assertFalse(is_solid(material_at(terrain,round(x)+dx,y-4,4)))
        # A later cave must not be refilled by a foundation.
        world['nodes'].append({'id':'cave-cut','kind':'terrain','order':100,'material':'Tunnel-tunnel',
                               'polygon':[[250,150],[350,150],[350,290],[250,290]]})
        result=detail_world(world)
        self.assertFalse(index_nodes(result)['village/instance-0']['export'])
        # Removing supporting ground after a successful generation also removes the old
        # automatic foundation, and fixing ground later recovers the unpinned cabin.
        modified=copy.deepcopy(first)
        modified['nodes'].append(world['nodes'][-1])
        failed=detail_world(modified,first)
        self.assertFalse(index_nodes(failed)['village/instance-0']['export'])
        self.assertNotIn('village/foundation-instance-0',index_nodes(failed))
        recovered=copy.deepcopy(failed);recovered['nodes']=[n for n in recovered['nodes'] if n['id']!='cave-cut']
        recovered=detail_world(recovered,failed)
        self.assertTrue(index_nodes(recovered)['village/instance-0']['export'])

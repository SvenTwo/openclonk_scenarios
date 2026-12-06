import copy
import unittest
from unittest.mock import patch

from ocworld.ecology import ecosystem_recipe
from ocworld.generation import detail_world
from ocworld.model import WorldError, index_nodes, semantic_node, stable_hash


def entry(ident,mode='surface',habitats=('forest',),anchor='bottom',width=12,height=24,**extra):
    return {'id':ident,'category':'vegetation','automation':'direct','habitats':list(habitats),
            'definition_group':'Objects.ocd','placement':{'mode':mode,'anchor':anchor,'width':width,'height':height},**extra}

CAT={'version':1,'objects':[
    entry('Tree_Coconut',height=60,width=40),entry('Flower',height=8),
    entry('Fish','water',('water',),'origin',12,12,category='animal'),
    entry('Seaweed','water',('water',),'bottom',12,32),
    entry('Vine','ceiling',('cave',),'origin',10,24,setup=[{'method':'AdjustPosition','notes':'verified'}]),
    entry('Butterfly','air',('forest',),'origin',12,12,category='animal'),
    entry('WoodenCabin',category='structure',width=80,height=60),
    entry('HiddenHelper','controller',automation='helper'),
    entry('Ruins',habitats=('ruins',),definition_group='Decoration.ocd'),
]}


def rectangle(ident,x,y,w,h,material='Earth-earth',order=1):
    return {'id':ident,'kind':'terrain','material':material,'order':order,
            'polygon':[[x,y],[x+w,y],[x+w,y+h],[x,y+h]]}


def scenario():
    return {'version':1,'id':'ecosystem-test','width':400,'height':400,'map_zoom':4,'spawn':[20,100],
            'nodes':[rectangle('ground',0,200,400,200),rectangle('pool',220,100,180,100,'Water-water',2),
                     rectangle('cave-air',40,260,120,100,'Tunnel-tunnel',3)]}


def region(ident,biome,include,x=0,y=0,**params):
    return {'id':ident,'kind':'region','generator':'ecosystem','x':x,'y':y,
            'params':{'biome':biome,'width':160,'height':240,'surface_y':200,
                      'include':include,'use_defaults':False,'showcase':True,**params}}


class EcologyTests(unittest.TestCase):
    def setUp(self):
        self.catalogue=patch('ocworld.ecology.load_catalogue',return_value=copy.deepcopy(CAT))
        self.catalogue.start();self.addCleanup(self.catalogue.stop)

    def test_defaults_include_exclude_and_groups(self):
        leaves=ecosystem_recipe({'biome':'forest','width':600,'height':300,'showcase':True,'exclude':['Flower']},'seed')
        self.assertIn('Tree_Coconut',{n['definition'] for n in leaves})
        self.assertNotIn('Flower',{n['definition'] for n in leaves})
        self.assertNotIn('HiddenHelper',{n['definition'] for n in leaves})
        explicit=ecosystem_recipe({'biome':'forest','use_defaults':False,'include':['Flower'],'showcase':True},'seed')
        self.assertEqual([n['definition'] for n in explicit],['Flower'])
        self.assertEqual(ecosystem_recipe({'biome':'ruins','showcase':True},'seed'),[])
        self.assertEqual(len(ecosystem_recipe({'biome':'ruins','showcase':True,'_definition_groups':['Objects.ocd','Decoration.ocd']},'seed')),1)
        with self.assertRaises(WorldError):ecosystem_recipe({'include':['Unknown']},'seed')
        with self.assertRaises(WorldError):ecosystem_recipe({'include':['HiddenHelper']},'seed')

    def test_visible_intent_directives_are_explicit_and_validated(self):
        world=scenario();node=region('forest','forest',['Flower'])
        node['intent']='A lush grove.\nInclude: Tree_Coconut, Butterfly\nExclude: Flower'
        world['nodes'].append(node)
        result=detail_world(world);definitions={n['definition'] for n in index_nodes(result)['forest']['children']}
        self.assertEqual(definitions,{'Tree_Coconut','Butterfly'})
        node['intent']='Include: TypoTree'
        with self.assertRaisesRegex(WorldError,'Unknown ecosystem'):
            detail_world(world)
        node['intent']='Include: Tree_Coconut; Butterfly'
        with self.assertRaisesRegex(WorldError,'comma-separated'):
            detail_world(world)

    def test_real_catalogue_defaults_emit_only_vetted_setup(self):
        import json
        from ocworld.ecology import CATALOGUE, BIOMES
        from ocworld.compiler import validate_setup
        catalogue=json.loads(CATALOGUE.read_text())
        entries={entry['id']:entry for entry in catalogue['objects']}
        used=set()
        with patch('ocworld.ecology.load_catalogue',return_value=catalogue):
            for biome in BIOMES:
                leaves=ecosystem_recipe({'biome':biome,'showcase':True,'width':1200,'height':800,
                                         '_definition_groups':['Objects.ocd','Decoration.ocd']},'catalogue-test')
                for leaf in leaves:
                    used.add(leaf['definition'])
                    self.assertTrue(entries[leaf['definition']].get('auto_select',True))
                    self.assertNotEqual(entries[leaf['definition']]['automation'],'helper')
                    validate_setup(leaf['definition'],leaf.get('setup',[]))
        self.assertGreater(len(used),60)

    def test_density_stable_survivors(self):
        p={'biome':'forest','use_defaults':False,'include':['Flower'],'width':800,'height':400,'density':1}
        full=ecosystem_recipe(p,'seed');sparse=ecosystem_recipe({**p,'density':.4},'seed')
        self.assertEqual(sparse,full[:len(sparse)])
        self.assertEqual(ecosystem_recipe({**p,'density':0},'seed'),[])

    def test_all_placement_modes_on_final_composed_terrain(self):
        world=scenario()
        world['nodes'] += [region('forest','forest',['Tree_Coconut','Butterfly']),
                           region('water','water',['Fish','Seaweed'],x=220,width=176,height=260,water_floor_y=200,water_y=148),
                           region('cave','cave',['Vine'],x=40,y=240,width=120,height=140,surface_y=120,ceiling_y=20)]
        detailed=detail_world(world);nodes=index_nodes(detailed)
        for ident in ('forest/Tree_Coconut-0','forest/Butterfly-0','water/Fish-0','water/Seaweed-0','cave/Vine-0'):
            self.assertTrue(nodes[ident]['export'],(ident,nodes[ident]['_placement'].get('warning')))
        self.assertEqual(nodes['forest/Tree_Coconut-0']['position'][1],200)
        self.assertEqual(nodes['water/Seaweed-0']['position'][1],200)
        self.assertEqual(nodes['cave/Vine-0']['position'][1],20)
        self.assertEqual(nodes['cave/Vine-0']['setup'],[{'method':'AdjustPosition','args':[]}])
        again=detail_world(detailed,detailed)
        self.assertEqual(stable_hash(detailed),stable_hash(again))

    def test_tree_root_margin_is_bounded_and_trunks_stay_clear(self):
        # A six-pixel hillside can enter the outer root zone, never the trunk.
        world=scenario();world['nodes']=[rectangle('slope',0,200,400,200)]
        world['nodes'].append({'id':'rise','kind':'terrain','material':'Earth-earth','order':2,
                               'polygon':[[0,192],[64,192],[64,400],[0,400]]})
        tree=region('tree','forest',['Tree_Coconut'],width=160,height=240,x_search=0)
        world['nodes'].append(tree)
        detailed=detail_world(world);obj=index_nodes(detailed)['tree/Tree_Coconut-0']
        self.assertTrue(obj['export'])
        self.assertEqual(obj['_placement']['root_margin'],12)
        # Moving the ridge into the canopy zone is rejected at fixed x.
        world['nodes'][1]['polygon']=[[0,180],[64,180],[64,400],[0,400]]
        blocked=index_nodes(detail_world(world))['tree/Tree_Coconut-0']
        self.assertFalse(blocked['export'])
        # Obstructing the center trunk remains invalid even inside the margin.
        world['nodes'][1]['polygon']=[[76,196],[84,196],[84,400],[76,400]]
        world['nodes'][2]['params']['support_search']=0
        blocked=index_nodes(detail_world(world))['tree/Tree_Coconut-0']
        self.assertFalse(blocked['export'])

    def test_bigrock_relief_matches_bounded_rounded_base(self):
        catalog=copy.deepcopy(CAT)
        catalog['objects'].append(entry('BigRock',width=40,height=40,category='environment'))
        world=scenario();world['nodes']=[rectangle('ground',0,200,400,200),
            rectangle('side-rise',0,184,64,216),region('boulder','forest',['BigRock'],x_search=0,support_search=0)]
        with patch('ocworld.ecology.load_catalogue',return_value=catalog):
            rock=index_nodes(detail_world(world))['boulder/BigRock-0']
            self.assertTrue(rock['export'])
            self.assertEqual(rock['_placement']['ground_relief'],20)
            # Higher rock penetrating the upper body still fails.
            world['nodes'][1]['polygon']=[[0,176],[64,176],[64,400],[0,400]]
            self.assertFalse(index_nodes(detail_world(world))['boulder/BigRock-0']['export'])
            # Relief never permits obstruction through the central contact column.
            world['nodes'][1]['polygon']=[[76,196],[84,196],[84,400],[76,400]]
            self.assertFalse(index_nodes(detail_world(world))['boulder/BigRock-0']['export'])

    def test_catalogue_examples_not_executed_and_opt_in_hazards(self):
        catalog=copy.deepcopy(CAT)
        catalog['objects'].append(entry('Hazard',auto_select=False,setup=[{'method':'ArbitraryExample','args':['placeholder'],'optional':True}]))
        catalog['objects'].append(entry('Relationship',automation='configured',auto_select=False,setup=[{'method':'SetTarget','args':['object_ref'],'optional':False}]))
        with patch('ocworld.ecology.load_catalogue',return_value=catalog):
            default=ecosystem_recipe({'biome':'forest','showcase':True},'seed')
            self.assertNotIn('Hazard',{n['definition'] for n in default})
            explicit=ecosystem_recipe({'biome':'forest','showcase':True,'use_defaults':False,'include':['Hazard']},'seed')
            self.assertNotIn('setup',explicit[0])
            with self.assertRaisesRegex(WorldError,'required setup'):
                ecosystem_recipe({'include':['Relationship']},'seed')

    def test_missing_medium_disables_object_without_false_success(self):
        world=scenario();world['nodes'].append(region('dry-fish','water',['Fish'],width=160,height=240))
        fish=index_nodes(detail_world(world))['dry-fish/Fish-0']
        self.assertFalse(fish['export']);self.assertIn('No valid water',fish['_placement']['warning'])

    def test_explicit_manual_override_preserved(self):
        world=scenario();world['nodes'].append(region('forest','forest',['Tree_Coconut']))
        first=detail_world(world);current=copy.deepcopy(first)
        index_nodes(current)['forest/Tree_Coconut-0']['position'][0]+=12
        second=detail_world(current,first)
        self.assertEqual(index_nodes(second)['forest/Tree_Coconut-0']['position'],index_nodes(current)['forest/Tree_Coconut-0']['position'])
        self.assertEqual(index_nodes(second)['forest/Tree_Coconut-0']['authoring'],'generated-overridden')

    def test_final_terrain_edit_moves_supported_object(self):
        world=scenario();world['nodes'].append(region('forest','forest',['Tree_Coconut']))
        first=detail_world(world);current=copy.deepcopy(first)
        current['nodes'][0]['polygon']=[[0,220],[400,220],[400,400],[0,400]]
        second=detail_world(current,first)
        self.assertEqual(index_nodes(second)['forest/Tree_Coconut-0']['position'][1],220)


if __name__=='__main__':unittest.main()

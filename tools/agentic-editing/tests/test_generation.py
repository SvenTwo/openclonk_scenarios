import copy
import unittest
from ocworld.checkout import engine_checkout
from ocworld.model import validate_world, index_nodes, WorldError, stable_hash
from ocworld.generation import detail_world
from ocworld.sync import synchronize, apply_edit, make_agent_job, apply_agent_patch


def fixture():
    return {'version':1,'id':'test','width':800,'height':600,'map_zoom':4,'spawn':[40,100],
            'nodes':[{'id':'beach','kind':'region','generator':'beach','params':{'width':400,'height':200}},
                     {'id':'trees','kind':'region','generator':'palms','params':{'width':400,'height':200,'count':5},'depends_on':['beach']} ]}


class DetailingTest(unittest.TestCase):
    def test_deterministic_noop(self):
        one=detail_world(fixture());two,report=synchronize(one,one)
        self.assertEqual(one,two);self.assertEqual(report['regenerated'],[])
    def test_fewer_trees_keep_positions(self):
        one=detail_world(fixture()); changed=copy.deepcopy(one)
        changed['nodes'][1]['params']['count']=2
        two=detail_world(changed,one)
        old=index_nodes(one);new=index_nodes(two)
        for i in range(2):self.assertEqual(old[f'trees/instance-{i}'],new[f'trees/instance-{i}'])
        self.assertNotIn('trees/instance-4',new)
    def test_manual_override_survives_regeneration(self):
        one=detail_world(fixture()); changed=copy.deepcopy(one)
        changed['nodes'][1]['children'][0]['position']=[90,190]
        changed['nodes'][1]['params']['count']=3
        two=detail_world(changed,one)
        self.assertEqual(index_nodes(two)['trees/instance-0']['position'],[90,190])
    def test_deletion_suppression(self):
        one=detail_world(fixture()); changed=copy.deepcopy(one)
        changed['nodes'][1]['children'].pop(0)
        changed['nodes'][1]['params']['count']=6
        two=detail_world(changed,one)
        self.assertNotIn('trees/instance-0',index_nodes(two))
        self.assertIn('trees/instance-0',two['nodes'][1]['suppressions'])
    def test_raw_source_retains_generated(self):
        one=detail_world(fixture());two=detail_world(fixture(),one)
        self.assertEqual(one,two)
    def test_dependency_invalidation(self):
        one=detail_world(fixture());changed=copy.deepcopy(one)
        changed['nodes'][0]['params']['height']=220
        two,report=synchronize(changed,one)
        self.assertEqual(report['regenerated'],['beach','trees'])
    def test_validation(self):
        one=fixture();one['nodes'][0]['depends_on']=['trees']
        self.assertTrue(any('cycle' in x for x in validate_world(one)))
    def test_stale_agent_rejected(self):
        one=detail_world(fixture());job=make_agent_job(one,'beach')
        patch={'target':'beach','base_hash':job['base_hash'],'children':[]}
        one['width']=900
        with self.assertRaisesRegex(WorldError,'Stale'):apply_agent_patch(one,job,patch)
    def test_agent_resolution_requires_acceptance(self):
        one=fixture();one['nodes'][0]['generator']='agent'
        one=detail_world(one)
        self.assertFalse(one['nodes'][0]['resolved'])
        self.assertFalse(detail_world(one,one)['nodes'][0]['resolved'])
        job=make_agent_job(one,'beach')
        two=apply_agent_patch(one,job,{'target':'beach','base_hash':job['base_hash'],'children':[]})
        self.assertTrue(detail_world(two,two)['nodes'][0]['resolved'])
    def test_library(self):
        one=fixture();one['library']={'small-grove':{'extends':'palms','params':{'count':2}}}
        one['nodes'][1].update(generator='small-grove',params={})
        self.assertEqual(len(detail_world(one)['nodes'][1]['children']),2)
    def test_reset_override(self):
        one=detail_world(fixture());moved=apply_edit(one,{'target':'trees/instance-0','operation':'move','position':[1,2]})
        reset=apply_edit(moved,{'target':'trees/instance-0','operation':'reset_override'})
        self.assertEqual(index_nodes(detail_world(reset,one))['trees/instance-0']['position'],index_nodes(one)['trees/instance-0']['position'])

if __name__=='__main__':unittest.main()

class CanonicalAndLibraryTest(unittest.TestCase):
    def test_figma_equivalent_leaf(self):
        from ocworld.model import semantic_node
        a={'id':'a','kind':'terrain','polygon':[[0,0],[10,0],[10,10]]}
        b={**a,'x':0.0,'y':0,'width':10,'height':10,'name':'Figma label','children':[]}
        self.assertEqual(stable_hash(semantic_node(a)),stable_hash(semantic_node(b)))
        self.assertEqual(stable_hash(1),stable_hash(1.0))
    def test_ancestor_move_invalidates_dependent(self):
        one=fixture()
        one['nodes'][0]={'id':'land','kind':'region','x':10,'children':[one['nodes'][0]]}
        one=detail_world(one)
        changed=copy.deepcopy(one);changed['nodes'][0]['x']=20
        _,report=synchronize(changed,one)
        self.assertIn('trees',report['regenerated'])
    def test_versioned_library_scopes_and_lock(self):
        import tempfile,json
        from pathlib import Path
        from ocworld.library import load_library
        with tempfile.TemporaryDirectory() as directory:
            path=Path(directory)
            for name,count in [('global',1),('repo',2),('scenario',3)]:
                (path/f'{name}.json').write_text(json.dumps({'version':1,'definitions':{'grove':{'version':'1','extends':'palms','params':{'count':count}}}}))
            world=load_library(fixture(),path/'repo.json',[path/'global.json'],path/'scenario.json')
            self.assertEqual(world['library']['grove']['params']['count'],3)
            # Explicit changed inline catalog must not silently replace a lock.
            world['library']['grove']['params']['count']=5
            with self.assertRaisesRegex(WorldError,'changed'):load_library(world)
    def test_inherited_defaults(self):
        world=fixture();world['nodes'][1].pop('params')
        world['nodes']=[{'id':'group','kind':'region','defaults':{'count':2},'children':world['nodes']}]
        self.assertEqual(len(index_nodes(detail_world(world))['trees']['children']),2)

class SynchronizationRegressionTest(unittest.TestCase):
    def test_real_fixture_three_syncs_identical(self):
        import json,tempfile
        from pathlib import Path
        from ocworld.compiler import compile_world
        root=engine_checkout()
        world=json.loads((Path(__file__).resolve().parents[1]/'examples/island.world.json').read_text())
        one,_=synchronize(world)
        two,r2=synchronize(world,one);three,r3=synchronize(world,two)
        self.assertEqual(one,two);self.assertEqual(two,three)
        self.assertEqual(r2['changed'],[]);self.assertEqual(r2['regenerated'],[])
        self.assertEqual(r3['changed'],[]);self.assertEqual(r3['regenerated'],[])
        with tempfile.TemporaryDirectory() as tmp:
            a=Path(tmp)/'a.ocs';b=Path(tmp)/'b.ocs'
            compile_world(one,a,root);compile_world(three,b,root)
            for filename in ('MapFg.bmp','MapBg.bmp','Objects.c','Script.c'):
                self.assertEqual((a/filename).read_bytes(),(b/filename).read_bytes())
    def test_float32_noise_not_override(self):
        from ocworld.model import semantic_node
        a={'id':'a','kind':'object','definition':'Chest','position':[114.4,50]}
        b={**a,'position':[114.4000015258789,50.0]}
        self.assertEqual(stable_hash(semantic_node(a)),stable_hash(semantic_node(b)))
    def test_annotation_once_and_raw_repeat(self):
        world=fixture()
        world['nodes'].append({'id':'less','kind':'annotation','target':'trees',
                               'edit':{'operation':'set_params','params':{'count':2}}})
        one,r1=synchronize(world)
        two,r2=synchronize(world,one)
        three,r3=synchronize(two,two)
        self.assertEqual(r1['applied_annotations'],['less'])
        self.assertEqual(r2['applied_annotations'],[])
        self.assertEqual(r3['applied_annotations'],[])
        self.assertEqual(one,two);self.assertEqual(two,three)
        self.assertEqual(len(index_nodes(two)['trees']['children']),2)
    def test_free_text_pending_not_guessed(self):
        world=fixture();world['nodes'].append({'id':'note','kind':'annotation','target':'trees','text':'Fewer trees please'})
        result,report=synchronize(world)
        self.assertEqual(len(index_nodes(result)['trees']['children']),5)
        self.assertEqual(report['pending_agent_requests'][0]['target'],'trees')

class LibraryReloadTest(unittest.TestCase):
    def test_external_update_not_hidden_by_materialized_catalog(self):
        import tempfile,json
        from pathlib import Path
        from ocworld.library import load_library
        with tempfile.TemporaryDirectory() as directory:
            path=Path(directory)/'library.json'
            definition={'version':1,'definitions':{'grove':{'version':'1','extends':'palms','params':{'count':2}}}}
            path.write_text(json.dumps(definition))
            one=load_library(fixture(),path)
            definition['definitions']['grove']['params']['count']=3
            path.write_text(json.dumps(definition))
            with self.assertRaisesRegex(WorldError,'changed'):load_library(one,path)
            one.pop('library_locks')
            two=load_library(one,path)
            self.assertEqual(two['library']['grove']['params']['count'],3)

class MaterializedAnnotationRegressionTest(unittest.TestCase):
    def test_repeated_stale_materialized_annotation_and_later_manual_edit(self):
        source=detail_world(fixture())
        source['nodes'].append({'id':'less','kind':'annotation','target':'trees',
                               'edit':{'operation':'set_params','params':{'count':3}}})
        one,_=synchronize(source)
        two,r2=synchronize(source,one)
        self.assertEqual(len(index_nodes(two)['trees']['children']),3)
        self.assertEqual(r2['applied_annotations'],[])
        self.assertEqual(r2['changed'],[])
        later=copy.deepcopy(source)
        index_nodes(later)['trees']['params']['count']=4
        three,_=synchronize(later,two)
        self.assertEqual(len(index_nodes(three)['trees']['children']),4)
    def test_stale_snapshot_cannot_resurrect_suppressed_leaf(self):
        source=detail_world(fixture())
        changed=apply_edit(source,{'operation':'delete','target':'trees/instance-0'})
        one,_=synchronize(changed,source)
        two,_=synchronize(source,one)
        self.assertNotIn('trees/instance-0',index_nodes(two))

class NestedProtectionTest(unittest.TestCase):
    def test_agent_preserves_generated_container_with_pinned_descendant(self):
        from ocworld.model import semantic_node
        world=detail_world(fixture())
        grandchild={'id':'nested-chest','kind':'object','definition':'Chest','position':[30,40],
                    'generated_by':'generated-room','pinned':True}
        child={'id':'generated-room','kind':'region','generated_by':'beach','children':[grandchild]}
        # Baseline includes pin, so protection cannot rely on accidental hash mismatch.
        child['generated_hash']=stable_hash(semantic_node(child))
        world['nodes'][0]['children'].append(child)
        job=make_agent_job(world,'beach')
        result=apply_agent_patch(world,job,{'target':'beach','base_hash':job['base_hash'],'children':[]})
        self.assertIn('nested-chest',index_nodes(result))
        with self.assertRaisesRegex(WorldError,'protected'):
            apply_agent_patch(world,job,{'target':'beach','base_hash':job['base_hash'],
                                       'children':[{'id':'generated-room','kind':'region'}]})
    def test_recipe_preserves_nested_pinned_content(self):
        from ocworld.model import semantic_node
        world=detail_world(fixture())
        child={'id':'generated-room','kind':'region','generated_by':'beach','children':[
            {'id':'nested-chest','kind':'object','definition':'Chest','position':[30,40],
             'generated_by':'generated-room','pinned':True}]}
        child['generated_hash']=stable_hash(semantic_node(child))
        world['nodes'][0]['children'].append(child)
        world['nodes'][0]['params']['height']=250
        self.assertIn('nested-chest',index_nodes(detail_world(world)))

class FigmaPaintOrderRegressionTest(unittest.TestCase):
    def test_reordered_children_and_frame_dimensions_are_semantically_equal(self):
        world=detail_world(fixture())
        reordered=copy.deepcopy(world)
        for node in reordered['nodes']:
            node['children'].reverse()
            node.update(width=400.0,height=200.0)
        detailed,report=synchronize(reordered,world)
        self.assertEqual(report['changed'],[])
        self.assertEqual(report['regenerated'],[])
        # Explicit composition order is meaningful even though organizational order isn't.
        index_nodes(reordered)['beach/sand']['order']=999
        _,changed=synchronize(reordered,world)
        self.assertIn('beach/sand',changed['changed'])

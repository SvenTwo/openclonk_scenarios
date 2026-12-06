import copy
import json
from pathlib import Path
import struct
import sys
import tempfile
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
from ocworld.checkout import engine_checkout
from ocworld.compiler import compile_world, make_artifacts, read_bmp_indices

REPO = engine_checkout()


def fixture():
    return {'version':1, 'id':'test', 'width':80, 'height':64, 'map_zoom':4, 'spawn':[8,12], 'nodes':[
        {'id':'mountain','kind':'region','x':8,'y':8,'children':[
            {'id':'rock','kind':'terrain','polygon':[[0,16],[64,16],[64,56],[0,56]],
             'material':'Rock-rock','order':0},
            {'id':'cave','kind':'region','x':8,'y':24,'children':[
                {'id':'air','kind':'terrain','polygon':[[0,0],[24,0],[24,16],[0,16]],
                 'material':'Tunnel-tunnel','order':1},
                {'id':'back','kind':'terrain','polygon':[[0,0],[24,0],[24,16],[0,16]],
                 'material':'Tunnel-tunnel','channel':'bg','order':1},
                {'id':'chest','kind':'object','definition':'Chest','position':[12,16],
                 'contents':['Shovel'],'anchor':'bottom'}]}]}]}


class CompilerTests(unittest.TestCase):
    def test_native_material_chunk_shapes_are_enabled(self):
        files, _ = make_artifacts(fixture(), REPO)
        self.assertNotIn(b'FlatChunkShapes=1', files['Scenario.txt'])

    def test_indexed_map_and_nested_objects(self):
        files, manifest = make_artifacts(fixture(), REPO)
        width,height,fg = read_bmp_indices(files['MapFg.bmp'])
        _,_,bg = read_bmp_indices(files['MapBg.bmp'])
        self.assertEqual((width,height),(20,16))
        self.assertEqual(struct.unpack_from('<H',files['MapFg.bmp'],28)[0],8)
        self.assertEqual(fg[6*width+2],50)
        self.assertEqual(fg[8*width+4],10)
        self.assertEqual(bg[8*width+4],10)
        self.assertIn(b'CreateObjectAbove(Chest, 28, 48, NO_OWNER)',files['Objects.c'])
        self.assertEqual(manifest['object_count'],1)

    def test_byte_deterministic_and_safe_replacement(self):
        with tempfile.TemporaryDirectory() as temp:
            out = Path(temp)/'World.ocs'
            first = compile_world(fixture(),out,REPO)
            before = {p.name:p.read_bytes() for p in out.iterdir()}
            second = compile_world(fixture(),out,REPO)
            self.assertEqual(first,second)
            self.assertEqual(before,{p.name:p.read_bytes() for p in out.iterdir()})
            (out/'Objects.c').write_text('manual edit')
            with self.assertRaisesRegex(ValueError,'manually modified'):
                compile_world(fixture(),out,REPO)
            self.assertEqual((out/'Objects.c').read_text(),'manual edit')

    def test_refuse_foreign_output(self):
        with tempfile.TemporaryDirectory() as temp:
            out = Path(temp)/'World.ocs'; out.mkdir()
            (out/'Script.c').write_text('authored')
            with self.assertRaisesRegex(ValueError,'not owned'):
                compile_world(fixture(),out,REPO)

    def test_reject_invalid_material_definition_and_duplicates(self):
        for key,value,match in [('material','Fake-rock','unknown material')]:
            world=fixture(); world['nodes'][0]['children'][0][key]=value
            with self.assertRaisesRegex(ValueError,match): make_artifacts(world,REPO)
        world=fixture(); world['nodes'][0]['children'][1]['children'][2]['definition']='NotReal'
        with self.assertRaisesRegex(ValueError,'unknown object'): make_artifacts(world,REPO)
        world=fixture(); world['nodes'].append(copy.deepcopy(world['nodes'][0]))
        with self.assertRaisesRegex(ValueError,'duplicate'): make_artifacts(world,REPO)

    def test_holes_and_export_disabled(self):
        world=fixture()
        rock=world['nodes'][0]['children'][0]
        rock['holes']=[[[0,16],[8,16],[8,24],[0,24]]]
        world['nodes'][0]['children'][1]['export']=False
        files,manifest=make_artifacts(world,REPO)
        width,_,fg=read_bmp_indices(files['MapFg.bmp'])
        self.assertEqual(fg[6*width+2],0)
        self.assertEqual(fg[8*width+4],50)
        self.assertEqual(manifest['object_count'],0)

    def test_invalid_dimensions_stale_region_and_bounds(self):
        world=fixture(); world['width']=81
        with self.assertRaisesRegex(ValueError,'divisible'): make_artifacts(world,REPO)
        world=fixture(); world['nodes'][0]['status']='dirty'
        with self.assertRaisesRegex(ValueError,'stale'): make_artifacts(world,REPO)
        world=fixture(); world['nodes'][0]['x']=100
        with self.assertRaisesRegex(ValueError,'bounds'): make_artifacts(world,REPO)

    def test_dialogue_materializes_script_and_validates_target(self):
        world=fixture()
        world['nodes'].append({'id':'intro','kind':'story','script_type':'dialogue',
                               'target':'chest','lines':['Hello, explorer.', 'Find the cave.']})
        files,manifest=make_artifacts(world,REPO)
        self.assertIn('System.ocg/GeneratedDialogues.c',files)
        self.assertIn(b'#appendto Dialogue',files['System.ocg/GeneratedDialogues.c'])
        self.assertIn(b'SetDialogue(',files['Objects.c'])
        self.assertEqual(manifest['story_count'],1)
        with tempfile.TemporaryDirectory() as temp:
            out=Path(temp)/'World.ocs'
            compile_world(world,out,REPO)
            compile_world(world,out,REPO)
            self.assertTrue((out/'System.ocg/GeneratedDialogues.c').is_file())
        world['nodes'][-1]['target']='deleted-object'
        with self.assertRaisesRegex(ValueError,'target'):
            make_artifacts(world,REPO)

    def test_stale_generator_rejected_without_regeneration(self):
        from ocworld.generation import detail_world
        world={'version':1,'id':'generated','width':480,'height':320,'map_zoom':4,
               'spawn':[10,10],'nodes':[{'id':'mountain','kind':'region','generator':'mountain',
                 'params':{'width':400,'height':240},'intent':'Rocky mountain'}]}
        resolved=detail_world(world)
        if isinstance(resolved, tuple): resolved=resolved[0]
        make_artifacts(resolved,REPO)
        resolved['nodes'][0]['intent']='New mountain intent'
        with self.assertRaisesRegex(ValueError,'stale generation'):
            make_artifacts(resolved,REPO)

    def test_compiler_lock_rejected(self):
        with tempfile.TemporaryDirectory() as temp:
            out=Path(temp)/'World.ocs'
            (Path(temp)/'.World.ocs.ocworld-lock').write_text('')
            with self.assertRaisesRegex(ValueError,'locked'):
                compile_world(fixture(),out,REPO)

    def test_cave_uses_traversable_foreground_and_background_tunnel(self):
        from ocworld.generation import detail_world
        world={'version':1,'id':'cave','width':400,'height':320,'map_zoom':4,
               'spawn':[10,10],'nodes':[{'id':'cave','kind':'region','generator':'cave',
                 'x':20,'y':20,'params':{'width':300,'height':200}}]}
        resolved=detail_world(world)
        files,manifest=make_artifacts(resolved,REPO)
        width,_,fg=read_bmp_indices(files['MapFg.bmp'])
        _,_,bg=read_bmp_indices(files['MapBg.bmp'])
        self.assertEqual((fg[25*width+25],bg[25*width+25]),(10,10))
        self.assertIn(b'GetBackMaterial',files['Script.c'])
        self.assertTrue(any(s['material']=='Tunnel' for s in manifest['terrain_samples']))

    def test_invisible_background_rejected(self):
        world=fixture()
        cave=world['nodes'][0]['children'][1]
        cave['children'][0]['operation']='clear'
        with self.assertRaisesRegex(ValueError,'zero foreground.*Tunnel-tunnel'):
            make_artifacts(world,REPO)

    def test_generated_placement_revalidated_without_mutation(self):
        from ocworld.model import semantic_node,stable_hash
        world=fixture()
        child={'id':'loam','kind':'object','definition':'Loam','position':[12,28],
               'anchor':'origin','generated_by':'mountain','authoring':'generated',
               '_placement':{'mode':'buried','allowed':['Rock']}}
        child['generated_hash']=stable_hash(semantic_node(child))
        world['nodes'].append(child)
        make_artifacts(world,REPO)
        original=copy.deepcopy(world)
        world['nodes'][0]['children'][0]['material']='Sand-sand'
        with self.assertRaisesRegex(ValueError,'stale buried placement'):
            make_artifacts(world,REPO)
        child['pinned']=True
        make_artifacts(world,REPO)
        self.assertEqual(original['nodes'][-1]['position'],child['position'])

    def test_generated_surface_footprint_and_override(self):
        from ocworld.model import semantic_node,stable_hash
        world=fixture()
        child={'id':'tree','kind':'object','definition':'Tree_Coconut','position':[12,24],
               'anchor':'bottom','generated_by':'mountain','authoring':'generated',
               '_placement':{'mode':'surface','support_offsets':[0]}}
        child['generated_hash']=stable_hash(semantic_node(child))
        world['nodes'].append(child)
        make_artifacts(world,REPO)
        child['_placement']['support_offsets']=[0,-12]
        with self.assertRaisesRegex(ValueError,'stale surface placement'):
            make_artifacts(world,REPO)
        child['authoring']='generated-overridden'
        make_artifacts(world,REPO)

    def test_definition_group_optin_and_typed_setup(self):
        world=fixture()
        world['nodes'].append({'id':'sign','kind':'object','definition':'StoneSign','position':[4,4],
                               'anchor':'origin','setup':[{'method':'SetInscription','args':['Welcome']} ]})
        with self.assertRaisesRegex(ValueError,'unknown object'):
            make_artifacts(world,REPO)
        world['definition_groups']=['Objects.ocd','Decoration.ocd']
        files,manifest=make_artifacts(world,REPO)
        self.assertIn(b'Definition2=Decoration.ocd',files['Scenario.txt'])
        self.assertIn(b'->SetInscription("Welcome")',files['Objects.c'])
        world['nodes'][-1]['setup']=[{'method':'RemoveObject','args':[]}]
        with self.assertRaisesRegex(ValueError,'unsupported setup'):
            make_artifacts(world,REPO)
        world['definition_groups']=['Objects.ocd','../Unsafe.ocd']
        with self.assertRaisesRegex(ValueError,'definition_groups'):
            make_artifacts(world,REPO)

    def test_survival_identity_checks_are_optin(self):
        world=fixture()
        files,_=make_artifacts(world,REPO)
        self.assertNotIn(b'CheckWorldSurvival',files['Script.c'])
        world['validation']={'survival_frames':45}
        files,manifest=make_artifacts(world,REPO)
        self.assertIn(b'static g_ocworld_instances;',files['Objects.c'])
        self.assertIn(b'Scenario.CheckWorldSurvival, 45, 1',files['Script.c'])
        self.assertIn(b'record[2] && !record[1]',files['Script.c'])
        self.assertEqual(manifest['survival_frames'],45)

    def test_ecology_ceiling_and_water_and_native_snap(self):
        from ocworld.model import semantic_node,stable_hash
        world=fixture()
        stalactite={'id':'ceiling','kind':'object','definition':'Stalactite','position':[28,32],
                    'anchor':'origin','generated_by':'cave','authoring':'generated',
                    '_placement':{'mode':'ceiling','ecology':True,'clearance_width':8,'clearance_height':8,'search':16}}
        stalactite['generated_hash']=stable_hash(semantic_node(stalactite))
        world['nodes'].append(stalactite)
        files,_=make_artifacts(world,REPO)
        self.assertIn(b'LandscapeWidth() != 80 || LandscapeHeight() != 64',files['Script.c'])
        self.assertIn(b'func OcworldFindAnchor',files['Objects.c'])
        self.assertNotIn(b' ? ',files['Objects.c'])
        self.assertIn(b'OCWORLD_PLACED',files['Objects.c'])
        self.assertIn(b'-= 2;',files['Objects.c'])
        world['nodes'][-1]['_placement']['mode']='water'
        with self.assertRaisesRegex(ValueError,'stale water placement'):
            make_artifacts(world,REPO)
        world['nodes'][-1]['authoring']='generated-overridden'
        make_artifacts(world,REPO)

    def test_flower_skin_range_and_setup_argument_types(self):
        world=fixture()
        flower={'id':'flower','kind':'object','definition':'Flower','position':[12,24],
                'setup':[{'method':'SetSkin','args':[2]}]}
        world['nodes'].append(flower)
        files,_=make_artifacts(world,REPO)
        self.assertIn(b'->SetSkin(2)',files['Objects.c'])
        flower['setup'][0]['args']=[4]
        with self.assertRaisesRegex(ValueError,'outside supported range'):
            make_artifacts(world,REPO)
        flower['setup'][0]['args']=[True]
        with self.assertRaisesRegex(ValueError,'finite number'):
            make_artifacts(world,REPO)

    def test_tree_root_margin_does_not_allow_buried_trunk_or_crown(self):
        from ocworld.model import semantic_node,stable_hash
        tree={'id':'tree','kind':'object','definition':'Tree_Coconut','position':[40,64],
              'anchor':'bottom','generated_by':'grove','authoring':'generated',
              '_placement':{'mode':'surface','support_offsets':[0],'clearance_width':40,
                            'clearance_height':48,'root_margin':12}}
        tree['generated_hash']=stable_hash(semantic_node(tree))
        world={'version':1,'id':'root-margin','width':80,'height':80,'map_zoom':4,'spawn':[8,8],
               'nodes':[{'id':'ground','kind':'terrain','polygon':[[0,64],[80,64],[80,80],[0,80]],'material':'Rock-rock'},
                        {'id':'slope','kind':'terrain','polygon':[[16,56],[24,56],[24,64],[16,64]],'material':'Rock-rock'},tree]}
        make_artifacts(world,REPO)
        tree['_placement']['root_margin']=0
        with self.assertRaisesRegex(ValueError,'clearance'):
            make_artifacts(world,REPO)
        tree['_placement']['root_margin']=12
        world['nodes'][1]['polygon']=[[36,56],[44,56],[44,64],[36,64]]
        with self.assertRaisesRegex(ValueError,'placement'):
            make_artifacts(world,REPO)
        world['nodes'][1]['polygon']=[[16,48],[24,48],[24,64],[16,64]]
        with self.assertRaisesRegex(ValueError,'clearance'):
            make_artifacts(world,REPO)

    def test_boulder_collision_profile_is_explicit_and_bounded(self):
        from ocworld.model import semantic_node,stable_hash
        rock={'id':'boulder','kind':'object','definition':'BigRock','position':[40,64],
              'anchor':'bottom','generated_by':'rocks','authoring':'generated',
              '_placement':{'mode':'surface','support_offsets':[0],'clearance_width':40,
                            'clearance_height':40,'ground_relief':20,'ecology':True,'x_search':32}}
        rock['generated_hash']=stable_hash(semantic_node(rock))
        world={'version':1,'id':'boulder','width':80,'height':80,'map_zoom':4,'spawn':[8,8],
               'nodes':[{'id':'ground','kind':'terrain','polygon':[[0,64],[80,64],[80,80],[0,80]],'material':'Rock-rock'},
                        {'id':'slope','kind':'terrain','polygon':[[16,48],[24,48],[24,64],[16,64]],'material':'Rock-rock'},rock]}
        files,_=make_artifacts(world,REPO)
        self.assertIn(b'Margin=20, XSearch=16',files['Objects.c'])
        self.assertIn(b'return [px,y]',files['Objects.c'])
        rock['_placement']['ground_relief']=21
        with self.assertRaisesRegex(ValueError,'invalid boulder'):
            make_artifacts(world,REPO)
        rock['_placement']['ground_relief']=20
        world['nodes'][1]['polygon']=[[16,40],[24,40],[24,64],[16,64]]
        with self.assertRaisesRegex(ValueError,'clearance'):
            make_artifacts(world,REPO)

    def test_cloud_constructor_may_only_lift_into_in_bounds_sky(self):
        world=fixture();world['nodes'].append({'id':'cloud','kind':'object','definition':'Cloud','anchor':'origin','position':[40,12]})
        files,_=make_artifacts(world,REPO)
        script=files['Objects.c']
        self.assertIn(b'Cloud constructor placement invalid',script)
        self.assertIn(b'GetY() > 12',script)
        self.assertIn(b'GetY() < 0',script)
        self.assertIn(b'GetY() >= 64',script)
        self.assertIn(b'GetMaterial() != Material("Sky")',script)
        self.assertIn(b'OCWORLD_CONSTRUCTOR_POSITION',script)
        self.assertIn(b'GetX() != 40',script)

    def test_grass_root_profile_allows_only_three_pixel_base_relief(self):
        from ocworld.model import semantic_node,stable_hash
        grass={'id':'grass','kind':'object','definition':'Grass','position':[40,64],
               'anchor':'bottom','generated_by':'meadow','authoring':'generated',
               '_placement':{'mode':'surface','support_offsets':[0],'clearance_width':12,
                             'clearance_height':7,'root_margin':3,'ecology':True}}
        grass['generated_hash']=stable_hash(semantic_node(grass))
        world={'version':1,'id':'grass-root','width':80,'height':80,'map_zoom':1,'spawn':[8,8],
               'nodes':[{'id':'ground','kind':'terrain','polygon':[[0,64],[80,64],[80,80],[0,80]],'material':'Earth-earth'},
                        {'id':'ledge','kind':'terrain','polygon':[[33,62],[35,62],[35,64],[33,64]],'material':'Earth-earth'},grass]}
        files,_=make_artifacts(world,REPO)
        self.assertIn(b'Margin=3',files['Objects.c'])
        grass['_placement']['root_margin']=4
        with self.assertRaisesRegex(ValueError,'root margin'):
            make_artifacts(world,REPO)
        grass['_placement']['root_margin']=3
        world['nodes'][1]['polygon']=[[39,62],[41,62],[41,64],[39,64]]
        with self.assertRaisesRegex(ValueError,'placement'):
            make_artifacts(world,REPO)
        world['nodes'][1]['polygon']=[[33,60],[35,60],[35,64],[33,64]]
        with self.assertRaisesRegex(ValueError,'clearance'):
            make_artifacts(world,REPO)

    def test_added_output_file_preserved(self):
        with tempfile.TemporaryDirectory() as temp:
            out=Path(temp)/'World.ocs'; compile_world(fixture(),out,REPO)
            (out/'UserNotes.txt').write_text('keep me')
            with self.assertRaisesRegex(ValueError,'added/deleted'):
                compile_world(fixture(),out,REPO)


if __name__ == '__main__': unittest.main()

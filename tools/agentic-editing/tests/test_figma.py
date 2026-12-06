import json
import unittest
from unittest.mock import patch
from ocworld.figma import FigmaError, normalize_snapshot, parse_polygon, fetch_snapshot


def node(eid,kind,x=0,y=0,**extra):
    meta={'id':eid,'kind':kind};meta.update(extra.pop('meta',{}))
    n={'id':'figma-'+eid,'type':'FRAME','name':eid,'relativeTransform':[[1,0,x],[0,1,y]],
       'width':200,'height':100,'sharedPluginData':{'openclonk':{'entity':json.dumps(meta)}}}
    n.update(extra);return n


class FigmaTests(unittest.TestCase):
    def snapshot(self,children):
        return {'root':node('world','scenario',1000,900,children=children,meta={'version':1,'map_zoom':4,'spawn':[10,20]})}

    def test_nested_drag_and_live_polygon(self):
        terrain=node('rock','terrain',5,7,type='VECTOR',meta={'material':'Rock-rock','polygon':[[99,99]]},
                     vectorPaths=[{'data':'M 0 0 L 40 0 L 40 20 L 0 20 Z'}])
        result=normalize_snapshot(self.snapshot([node('mountain','region',20,30,children=[terrain])]))
        region=result['nodes'][0];leaf=region['children'][0]
        self.assertEqual((region['x'],region['y']),(20,30))
        self.assertEqual(leaf['polygon'],[[0,0],[40,0],[40,20],[0,20]])
        self.assertEqual((leaf['x'],leaf['y']),(5,7))
        self.assertEqual(result['width'],200)
        self.assertEqual(region['params']['width'],200)

    def test_object_anchor_comes_from_marker(self):
        chest=node('chest','object',14,24,meta={'definition':'Chest','position':[99,99],'marker_offset':[6,6]})
        result=normalize_snapshot(self.snapshot([chest]))
        self.assertEqual(result['nodes'][0]['position'],[20,30])

    def test_rest_nodes_geometry(self):
        rect=node('sand','terrain',type='RECTANGLE',meta={'material':'Sand-sand'})
        root=self.snapshot([rect])['root'];root['size']={'x':200,'y':100};del root['width'];del root['height']
        result=normalize_snapshot({'nodes':{'1:2':{'document':root}}})
        self.assertEqual(result['nodes'][0]['polygon'],[[0,0],[200,0],[200,100],[0,100]])

    def test_unmarked_wrapper_translation(self):
        wrapper=node('wrapper','region',12,15,children=[node('chest','object',4,6)])
        del wrapper['sharedPluginData']
        result=normalize_snapshot(self.snapshot([wrapper]))
        self.assertEqual(result['nodes'][0]['position'],[16,21])

    def test_imported_region_does_not_change_recipe_until_resized(self):
        intent=node('intent','intent',characters='New mountain intent')
        region=node('mountain','region',meta={'generator':'mountain','params':{},'_frame_size':[200,100]},children=[intent])
        out=normalize_snapshot(self.snapshot([region]))['nodes'][0]
        self.assertEqual(out['params'],{})
        self.assertEqual(out['intent'],'New mountain intent')
        self.assertNotIn('_frame_size',out)
        region['width']=240
        out=normalize_snapshot(self.snapshot([region]))['nodes'][0]
        self.assertEqual(out['params']['width'],240)

    def test_bridge_script_replacement_requires_baseline(self):
        from ocworld.figma import materialize_script, snapshot_script
        self.assertIn('getNodeByIdAsync("1:2")',snapshot_script('1:2'))
        with self.assertRaisesRegex(FigmaError,'expected_snapshot'):
            materialize_script({'nodes':[]},'1:2')
        self.assertIn('ocImportWorld',materialize_script({'nodes':[]}))

    def test_bridge_draw_order_and_complete_created_ids(self):
        import shutil, subprocess
        from pathlib import Path
        if not shutil.which('node'):
            self.skipTest('node is needed for bridge behavior test')
        bridge=(Path(__file__).resolve().parents[1]/'bridge/import.js').read_text()
        mock=r"""
        let sequence=0; const nodes=[];
        function make(type) {
          const n={id:String(++sequence),type,children:[],width:1,height:1,
            resize(w,h){this.width=w;this.height=h;},
            appendChild(c){this.children.push(c);},
            setSharedPluginData(){},remove(){}};
          nodes.push(n); return n;
        }
        const figma={editorType:'figma',loadFontAsync:async()=>{},
          createFrame:()=>make('FRAME'),createVector:()=>make('VECTOR'),
          createEllipse:()=>make('ELLIPSE'),createText:()=>make('TEXT'),
          viewport:{scrollAndZoomIntoView(){}}};
        const polygon=[[20,30],[60,30],[60,70],[20,70]];
        const world={id:'world',width:400,height:300,nodes:[{
          id:'mountain',kind:'region',intent:'Mountain intent',children:[
            {id:'cave',kind:'region',children:[{id:'cut',kind:'terrain',polygon,order:20}]},
            {id:'rock',kind:'terrain',polygon,order:10}
          ]},{id:'beach',kind:'region',children:[
            {id:'palms',kind:'region',children:[{id:'palm',kind:'object',position:[20,20]}]},
            {id:'sand',kind:'terrain',polygon,order:5}
          ]}]};
        ocImportWorld(world).then(result=>{
          const mountain=nodes.find(n=>n.name==='mountain');
          const beach=nodes.find(n=>n.name==='beach');
          process.stdout.write(JSON.stringify({result,count:nodes.length,
            mountain:mountain.children.map(n=>n.name),beach:beach.children.map(n=>n.name),
            vector:{x:mountain.children[0].x,y:mountain.children[0].y,path:mountain.children[0].vectorPaths[0].data}}));
        }).catch(error=>{console.error(error);process.exit(1);});
        """
        proc=subprocess.run(['node','-e',bridge+'\n'+mock],check=True,capture_output=True,text=True)
        result=json.loads(proc.stdout)
        self.assertEqual(result['mountain'],['rock','cave','Intent — mountain'])
        self.assertEqual(result['beach'],['sand','palms'])
        self.assertEqual(len(result['result']['createdNodeIds']),result['count'])
        self.assertIn('mountain',result['result']['intentNodes'])
        self.assertTrue(result['result']['previewLimitations'])
        self.assertEqual(result['vector'],{'x':20,'y':30,'path':'M 0 0 L 40 0 L 40 40 L 0 40 Z'})

    def test_real_figma_vector_normalization_fixture(self):
        from pathlib import Path
        path=Path(__file__).parent/'fixtures/figma-normalized-vector.json'
        snapshot=json.loads(path.read_text())
        sand=snapshot['root']['children'][0]['children'][0]
        metadata=json.loads(sand['sharedPluginData']['openclonk']['entity'])
        original=metadata['polygon']
        # Actual staging returned path at (0,0) for authored sand at y=400.
        # Corrected bridge stores the offset and places the vector at y=400.
        self.assertEqual(original[0],[0,400])
        self.assertTrue(sand['vectorPaths'][0]['data'].startswith('M 0 0 '))
        metadata['_polygon_offset']=[0,400]
        sand['sharedPluginData']['openclonk']['entity']=json.dumps(metadata)
        sand['relativeTransform'][1][2]=400
        terrain=normalize_snapshot(snapshot)['nodes'][0]['children'][0]
        self.assertEqual(terrain['polygon'],original)
        self.assertEqual(terrain['y'],0)
        sand['relativeTransform'][1][2]=416
        terrain=normalize_snapshot(snapshot)['nodes'][0]['children'][0]
        self.assertEqual(terrain['y'],16)
        self.assertNotIn('_polygon_offset',terrain)

    def test_real_float32_snapshot_restores_authored_precision(self):
        from pathlib import Path
        from ocworld.model import semantic_node, stable_hash
        snapshot=json.loads((Path(__file__).parent/'fixtures/figma-float32-roundtrip.json').read_text())
        actual=normalize_snapshot(snapshot)['nodes'][0]['children']
        original=snapshot['root']['children'][0]['children']
        for raw,entity in zip(original,actual):
            meta=json.loads(raw['sharedPluginData']['openclonk']['entity'])
            self.assertEqual(entity['generated_hash'],stable_hash(semantic_node(entity)),entity['id'])
            if entity['kind']=='terrain':
                self.assertEqual(entity['polygon'],meta['polygon'])
                self.assertEqual((entity['x'],entity['y']),(0,0))
            else:
                self.assertEqual(entity['position'],meta['position'])
        # A genuine one-pixel drag must still survive precision recovery.
        for raw in original:
            raw['relativeTransform'][0][2]+=1
        dragged=normalize_snapshot(snapshot)['nodes'][0]['children']
        for before,after in zip(actual,dragged):
            self.assertNotEqual(after['generated_hash'],stable_hash(semantic_node(after)),after['id'])
            if after['kind']=='terrain':
                self.assertAlmostEqual(after['x']-before['x'],1,places=3)
                self.assertEqual(after['polygon'],before['polygon'])
            else:
                self.assertAlmostEqual(after['position'][0]-before['position'][0],1,places=3)

    def test_duplicate_ids_rejected(self):
        with self.assertRaisesRegex(FigmaError,'duplicate'):
            normalize_snapshot(self.snapshot([node('a','object'),node('a','object')]))

    def test_rotation_rejected(self):
        n=node('a','object');n['relativeTransform']=[[0,-1,0],[1,0,0]]
        with self.assertRaisesRegex(FigmaError,'Rotation'):
            normalize_snapshot(self.snapshot([n]))

    def test_paths_relative_and_curves(self):
        self.assertEqual(parse_polygon('M 10 20 h 30 v 40 h -30 z'),[[10,20],[40,20],[40,60],[10,60]])
        for path in ['M0 0 Q 1 2 3 4 Z','M0 0 L1 1','M0 0 L2 0 L2 2Z M3 3 L4 4Z']:
            with self.assertRaises(FigmaError):parse_polygon(path)

    def test_missing_auth_and_bad_key(self):
        with patch.dict('os.environ',{},clear=True):
            with self.assertRaisesRegex(FigmaError,'FIGMA_ACCESS_TOKEN'):fetch_snapshot('key')
        with self.assertRaisesRegex(FigmaError,'file key'):fetch_snapshot('https://figma.com',token='secret')

    def test_root_selection(self):
        roots=[self.snapshot([])['root'],node('world2','scenario')]
        with self.assertRaisesRegex(FigmaError,'exactly one'):
            normalize_snapshot({'document':{'children':roots}})
        selected=normalize_snapshot({'document':{'children':roots}},'figma-world2')
        self.assertEqual(selected['id'],'world2')


if __name__=='__main__':unittest.main()

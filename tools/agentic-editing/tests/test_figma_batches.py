import json
from pathlib import Path
import shutil
import subprocess
import unittest

from ocworld.figma import FigmaError, materialize_scripts, normalize_snapshot

BASE=Path(__file__).resolve().parents[1]
MOCK=(Path(__file__).parent/'fixtures/mock-figma.js').read_text()
EXPORT=(BASE/'bridge/export.js').read_text()


def world(count=80):
    return {'version':1,'id':'world','title':'Batch test','width':800,'height':600,'map_zoom':4,'spawn':[40,40],
            'nodes':[{'id':'mountain','kind':'region','intent':'Mountain with nested cave','params':{'width':600,'height':500},
                      'children':[{'id':'rock','kind':'terrain','material':'Rock-rock','order':10,'polygon':[[10,100],[500,100],[500,500],[10,500]]},
                                  {'id':'cave','kind':'region','x':20,'y':40,'params':{'width':200,'height':100},'children':[
                                      {'id':f'object-{i}','kind':'object','definition':'Chest','position':[i*2,20],'note':'large metadata '*25}
                                      for i in range(count)]}]}]}


@unittest.skipUnless(shutil.which('node'),'node required for bridge transaction behavior')
class BatchTests(unittest.TestCase):
    def run_js(self,body):
        result=subprocess.run(['node'],input=MOCK+'\n'+EXPORT+'\n(async()=>{\n'+body+'\n})().catch(e=>{console.error(e);process.exit(1)});',
                              text=True,capture_output=True,check=True)
        return json.loads(result.stdout)

    def test_sequential_batches_retry_and_roundtrip(self):
        source=world();scripts=materialize_scripts(source,max_chars=16000)
        self.assertGreater(len(scripts),3)
        self.assertTrue(all(len(script)<=16000 for script in scripts))
        body='const scripts='+json.dumps(scripts)+';const results=[];let root;\n'
        body+='''const AsyncFunction=Object.getPrototypeOf(async function(){}).constructor;
        for(let i=0;i<scripts.length;i++) {
          const execute=new AsyncFunction('figma',scripts[i]);
          const result=await execute(figma);results.push(result);
          root=await figma.getNodeByIdAsync(result.rootId);
          if(i<scripts.length-1 && JSON.parse(root.getSharedPluginData('openclonk','entity')).kind!=='draft') throw Error('Partial scenario published');
          const before=allNodes.size;const replay=await execute(figma);
          if(before!==allNodes.size)throw Error('Retry duplicated nodes');
        }
        process.stdout.write(JSON.stringify({results,snapshot:ocExportWorld(root),count:allNodes.size}));'''
        result=self.run_js(body)
        self.assertEqual(result['results'][-1]['status'],'complete')
        self.assertEqual(result['count'],len(result['results'][-1]['affectedNodeIds']))
        normalized=normalize_snapshot(result['snapshot'])
        mountain=normalized['nodes'][0]
        self.assertEqual(mountain['children'][0]['polygon'],source['nodes'][0]['children'][0]['polygon'])
        cave=next(n for n in mountain['children'] if n['id']=='cave')
        self.assertEqual(len(cave['children']),80)
        self.assertEqual(cave['children'][10]['position'],[20,20])

    def test_stale_previous_root_blocks_finalization(self):
        setup="""const previous=figma.createFrame();previous.name='Original';previous.resize(800,600);
        previous.setSharedPluginData('openclonk','entity',JSON.stringify({kind:'scenario',id:'old',version:1}));"""
        expected=self.run_js(setup+'process.stdout.write(JSON.stringify(ocExportWorld(previous)));')
        scripts=materialize_scripts(world(3),'1',expected,max_chars=16000)
        body=setup+'const scripts='+json.dumps(scripts)+''';
        const AsyncFunction=Object.getPrototypeOf(async function(){}).constructor;
        let root;
        for(const code of scripts.slice(0,-1)) {const r=await new AsyncFunction('figma',code)(figma);root=await figma.getNodeByIdAsync(r.rootId);}
        previous.x=12;
        let error='';try{await new AsyncFunction('figma',scripts.at(-1))(figma);}catch(e){error=e.message;}
        process.stdout.write(JSON.stringify({error,oldVisible:previous.visible,draftVisible:root.visible,kind:JSON.parse(root.getSharedPluginData('openclonk','entity')).kind}));'''
        result=self.run_js(body)
        self.assertIn('Design changed',result['error'])
        self.assertTrue(result['oldVisible'])
        self.assertFalse(result['draftVisible'])
        self.assertEqual(result['kind'],'draft')

    def test_missing_batch_and_changed_draft_rejected(self):
        scripts=materialize_scripts(world(),max_chars=16000)
        body='const scripts='+json.dumps(scripts)+''';const AsyncFunction=Object.getPrototypeOf(async function(){}).constructor;
        const first=await new AsyncFunction('figma',scripts[0])(figma);
        let error='';try{await new AsyncFunction('figma',scripts[2])(figma);}catch(e){error=e.message;}
        const next=await new AsyncFunction('figma',scripts[1])(figma);
        const edited=await figma.getNodeByIdAsync(next.entityNodes.rock);edited.x+=4;
        let conflict='';try{await new AsyncFunction('figma',scripts[1])(figma);}catch(e){conflict=e.message;}
        process.stdout.write(JSON.stringify({error,conflict}));'''
        result=self.run_js(body)
        self.assertIn('sequence',result['error'])
        self.assertIn('changed',result['conflict'])

    def test_large_expected_snapshot_is_chunked_and_compared(self):
        setup="""const previous=figma.createFrame();previous.name='Original';previous.resize(800,600);
        previous.setSharedPluginData('openclonk','entity',JSON.stringify({kind:'scenario',id:'old',version:1,note:'Large baseline '.repeat(4000)}));"""
        expected=self.run_js(setup+'process.stdout.write(JSON.stringify(ocExportWorld(previous)));')
        scripts=materialize_scripts(world(2),'1',expected,max_chars=16000)
        self.assertTrue(all(len(code)<=16000 for code in scripts))
        self.assertTrue(any('"stage":"baseline"' in code for code in scripts))
        body=setup+'const scripts='+json.dumps(scripts)+""";
        const AsyncFunction=Object.getPrototypeOf(async function(){}).constructor;let result;
        for(const code of scripts)result=await new AsyncFunction('figma',code)(figma);
        process.stdout.write(JSON.stringify({status:result.status,oldVisible:previous.visible,count:result.affectedNodeIds.length}));"""
        result=self.run_js(body)
        self.assertEqual(result['status'],'complete')
        self.assertFalse(result['oldVisible'])
        # The same chunked baseline detects a real edit before finalization.
        body=setup+'const scripts='+json.dumps(scripts)+""";
        const AsyncFunction=Object.getPrototypeOf(async function(){}).constructor;
        for(const code of scripts.slice(0,-1))await new AsyncFunction('figma',code)(figma);
        previous.name='Changed';let error='';
        try{await new AsyncFunction('figma',scripts.at(-1))(figma);}catch(e){error=e.message;}
        process.stdout.write(JSON.stringify({error,oldVisible:previous.visible}));"""
        result=self.run_js(body)
        self.assertIn('Design changed',result['error'])
        self.assertTrue(result['oldVisible'])

    def test_oversized_single_entity_rejected(self):
        source=world(1);source['nodes'][0]['intent']='X'*50000
        with self.assertRaisesRegex(FigmaError,'exceeds batch'):
            materialize_scripts(source)


if __name__=='__main__':unittest.main()

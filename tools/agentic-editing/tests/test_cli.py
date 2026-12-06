import json
from pathlib import Path
import subprocess
import sys
import tempfile
import unittest

from ocworld.checkout import engine_checkout

BASE=Path(__file__).resolve().parents[1]
CLI=BASE/'ocworld.py'

class CLITest(unittest.TestCase):
    def run_cli(self,*args,ok=True):
        result=subprocess.run([sys.executable,str(CLI),*map(str,args)],capture_output=True,text=True)
        self.assertEqual(result.returncode,0 if ok else 2,result.stderr)
        return json.loads(result.stdout) if ok else result.stderr

    def test_sync_noop_edit_and_guard(self):
        with tempfile.TemporaryDirectory() as tmp:
            p=Path(tmp);state=p/'state.json';out=p/'World.ocs'
            self.run_cli('sync','--source',BASE/'examples/island.world.json','--state',state,'--output',out)
            first={f.name:f.read_bytes() for f in out.iterdir() if f.is_file()}
            self.run_cli('sync','--source',BASE/'examples/island.world.json','--state',state,'--output',out)
            for key in ('MapFg.bmp','MapBg.bmp','Objects.c','Script.c'):
                self.assertEqual(first[key],(out/key).read_bytes())
            edit=p/'edit.json';edited=p/'edited.json'
            edit.write_text(json.dumps({'target':'palms','operation':'set_params','params':{'count':3}}))
            self.run_cli('edit',state,edit,'--output',edited)
            report=self.run_cli('sync','--source',edited,'--state',state,'--output',out)
            self.assertEqual(len(report['removed']),2)
            self.assertEqual(first['MapFg.bmp'],(out/'MapFg.bmp').read_bytes())
            (out/'Objects.c').write_text('// manual edit\n')
            error=self.run_cli('compile',state,'--output',out,ok=False)
            self.assertIn('modified',error.lower())

    def test_agent_job_revision_guard(self):
        with tempfile.TemporaryDirectory() as tmp:
            p=Path(tmp);job=p/'job.json';patch=p/'patch.json'
            self.run_cli('agent-job',BASE/'examples/island.world.json','cave','--output',job)
            data=json.loads(job.read_text())
            patch.write_text(json.dumps({'target':'cave','base_hash':'stale','children':[]}))
            self.assertIn('Stale',self.run_cli('apply-agent-patch',BASE/'examples/island.world.json',job,patch,'--output',p/'bad.json',ok=False))
            self.assertFalse((p/'bad.json').exists())

    def test_agent_runner_stdio_protocol(self):
        with tempfile.TemporaryDirectory() as tmp:
            p=Path(tmp);state=p/'world.json';out=p/'accepted.json'
            self.run_cli('detail','--source',BASE/'examples/island.world.json','--state',state)
            code = 'import json,sys; j=json.load(sys.stdin); print(json.dumps({"target":j["target"],"base_hash":j["base_hash"],"children":[{"id":"agent-stone","kind":"object","definition":"Rock","position":[20,30],"anchor":"origin"}]}))'
            self.run_cli('agent-run',state,'cave','--output',out,'--runner',sys.executable,'-c',code)
            world=json.loads(out.read_text())
            self.assertIn('agent-stone',out.read_text())
            self.assertEqual(world['version'],1)

    @unittest.skipUnless((engine_checkout()/'build/c4group').is_file(), 'c4group not built')
    def test_explicit_pack_keeps_inspectable_directory(self):
        with tempfile.TemporaryDirectory() as tmp:
            p=Path(tmp);folder=p/'World.ocs';archive=p/'Distribution.ocs'
            self.run_cli('sync','--source',BASE/'examples/island.world.json','--state',p/'state.json','--output',folder,'--pack',archive)
            self.assertTrue(folder.is_dir())
            self.assertTrue((folder/'MapFg.bmp').is_file())
            self.assertTrue(archive.is_file())
            self.assertGreater(archive.stat().st_size,0)

if __name__=='__main__':unittest.main()

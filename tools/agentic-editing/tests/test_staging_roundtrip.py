"""Regression using an actual exported staging Figma Design hierarchy."""
import json
from pathlib import Path
import unittest
from ocworld.checkout import engine_checkout
from ocworld.figma import normalize_snapshot
from ocworld.sync import synchronize
from ocworld.compiler import make_artifacts
from ocworld.model import index_nodes

BASE=Path(__file__).resolve().parents[1]
REPO = engine_checkout()

class StagingRoundtripTest(unittest.TestCase):
    def test_real_snapshot_is_stable_and_keeps_agent_detail(self):
        source=normalize_snapshot(json.loads((BASE/'tests/fixtures/staging-island.snapshot.json').read_text()))
        first,_=synchronize(source)
        second,report=synchronize(source,first)
        self.assertEqual(report['changed'],[])
        self.assertEqual(report['regenerated'],[])
        a,manifest=make_artifacts(first,REPO)
        b,_=make_artifacts(second,REPO)
        self.assertEqual(a,b)
        self.assertGreater(manifest['object_count'],5)
        self.assertGreater(manifest['terrain_count'],12)
        nodes=index_nodes(second)
        self.assertEqual(nodes['treasure']['position'],[202,98])
        self.assertEqual(nodes['cave/air']['material'],'Tunnel-tunnel')
        self.assertEqual(len(nodes['ore-detail']['children']),3)
        self.assertEqual(len(nodes['palms']['children']),3)

if __name__=='__main__':unittest.main()

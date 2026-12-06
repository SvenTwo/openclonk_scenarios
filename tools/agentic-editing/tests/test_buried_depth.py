import unittest
from ocworld.ecology import ecosystem_recipe
from ocworld.model import WorldError

class BuriedDepthTests(unittest.TestCase):
    def test_seeded_scatter_uses_varied_depths(self):
        params={'width':800,'height':600,'surface_y':100,'biome':'cave','include':['Rock'],
                'use_defaults':False,'buried_depth':[40,300],'density':1}
        nodes=ecosystem_recipe(params,'soil')
        self.assertEqual(nodes,ecosystem_recipe(params,'soil'))
        ys=[n['position'][1] for n in nodes]
        self.assertTrue(all(140<=y<=400 for y in ys))
        self.assertGreater(max(ys)-min(ys),50)
        with self.assertRaises(WorldError):ecosystem_recipe(dict(params,buried_depth=[300,40]),'soil')

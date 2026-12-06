import json
from pathlib import Path
import tempfile
import unittest
from ocworld.library import load_library

class CatalogueLibraryTest(unittest.TestCase):
    def test_catalogue_is_not_a_region_preset(self):
        with tempfile.TemporaryDirectory() as tmp:
            root=Path(tmp)
            (root/'catalogue.json').write_text(json.dumps({'version':1,'type':'environment-catalogue','objects':[]}))
            world=load_library({'version':1,'id':'w','nodes':[]},repository=root)
            self.assertEqual(world['library'],{})

import unittest
from unittest.mock import patch
from ocworld.coverage import catalogue_coverage

class CoverageTest(unittest.TestCase):
    def test_counts_types_not_instances_and_respects_disabled_parents(self):
        catalog={'objects':[{'id':'Fern','category':'vegetation','source':'x'},{'id':'Chest','category':'structure','source':'y'}]}
        world={'id':'w','nodes':[{'kind':'object','definition':'Fern'},{'kind':'object','definition':'Fern'},
               {'kind':'region','export':False,'children':[{'kind':'object','definition':'Chest'}]}]}
        with patch('ocworld.coverage.load_catalogue',return_value=catalog):report=catalogue_coverage(world)
        self.assertEqual(report['exported_types'],1)
        self.assertEqual(report['exported_instances'],2)
        self.assertEqual(report['catalogued_types'],2)

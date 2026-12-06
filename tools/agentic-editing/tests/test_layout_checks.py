from pathlib import Path
import unittest
from ocworld.checkout import engine_checkout
from ocworld.layout_checks import verify_landscape

REPO = engine_checkout()


def region(ident,box,material,order=0,channel='fg'):
    x,y,w,h=box
    return {'id':ident,'kind':'terrain','polygon':[[x,y],[x+w,y],[x+w,y+h],[x,y+h]],'material':material,'order':order,'channel':channel}


def fixture():
    world={'version':1,'id':'layout','width':128,'height':96,'map_zoom':4,'spawn':[8,8],'nodes':[
        region('ground',[0,24,128,72],'Rock-rock'),
        region('shaft',[16,16,24,48],'Tunnel-tunnel',10),
        region('shaft-back',[16,16,24,48],'Tunnel-tunnel',10,'bg'),
        region('chamber',[32,48,64,32],'Tunnel-tunnel',10),
        region('chamber-back',[32,48,64,32],'Tunnel-tunnel',10,'bg'),
        region('sea',[104,24,24,72],'Water-water',10)]}
    anchors={'surface_entrance':[24,24],'cave_chambers':{'gold':[64,64]},'ocean':[116,40]}
    return world,anchors


class LayoutChecksTests(unittest.TestCase):
    def test_connected_cave_without_ocean_leak(self):
        world,anchors=fixture();report=verify_landscape(world,REPO,anchors)
        self.assertTrue(report['success'],report['errors'])
        self.assertTrue(report['chambers']['gold']['dry_connected'])
        self.assertTrue(report['chambers']['gold']['clearance_connected'])
        self.assertFalse(report['ocean']['chambers_at_risk']['gold'])
        self.assertEqual(report['ocean']['water_surface_y'],24)
        self.assertGreater(report['metrics']['material_cells']['Tunnel'],0)
        self.assertTrue(report['metrics']['longest_axis_aligned_boundaries'])

    def test_leak_below_waterline_detected(self):
        world,anchors=fixture()
        world['nodes'] += [region('leak',[92,60,20,8],'Tunnel-tunnel',20),region('leak-back',[92,60,20,8],'Tunnel-tunnel',20,'bg')]
        report=verify_landscape(world,REPO,anchors)
        self.assertFalse(report['success'])
        self.assertTrue(report['ocean']['chambers_at_risk']['gold'])
        self.assertTrue(any('waterline' in error for error in report['errors']))

    def test_clearance_not_just_pixel_connectivity(self):
        world,anchors=fixture()
        world['nodes'].append(region('narrow',[20,24,20,24],'Rock-rock',20))
        anchors['surface_entrance']=[18,12]
        report=verify_landscape(world,REPO,anchors,clearance_width=8,clearance_height=8)
        self.assertTrue(report['chambers']['gold']['dry_connected'])
        self.assertFalse(report['chambers']['gold']['clearance_connected'])

    def test_lower_cave_flooding_detected_even_if_anchor_is_above_head(self):
        world,anchors=fixture()
        world['nodes'] += [region('leak',[92,60,20,8],'Tunnel-tunnel',20),region('leak-back',[92,60,20,8],'Tunnel-tunnel',20,'bg')]
        anchors['cave_chambers']['gold']=[64,12]
        report=verify_landscape(world,REPO,anchors)
        self.assertFalse(report['ocean']['chambers_at_risk']['gold'])
        self.assertTrue(report['ocean']['any_cave_connection'])
        self.assertGreater(report['ocean']['potentially_flooded_tunnel_cells'],0)
        self.assertFalse(report['success'])

    def test_dry_route_does_not_go_through_water(self):
        world,anchors=fixture()
        world['nodes'].append(region('water-plug',[16,32,24,12],'Water-water',20))
        report=verify_landscape(world,REPO,anchors)
        self.assertFalse(report['chambers']['gold']['dry_connected'])

    def test_invalid_anchor_and_multiple_chambers(self):
        world,anchors=fixture();anchors['cave_chambers']['outside']=[200,20]
        report=verify_landscape(world,REPO,anchors)
        self.assertFalse(report['success'])
        self.assertTrue(any('outside the world' in error for error in report['errors']))
        anchors['surface_entrance']=[float('nan'),0]
        with self.assertRaisesRegex(ValueError,'finite'):
            verify_landscape(world,REPO,anchors)


if __name__=='__main__':unittest.main()

"""Build the mining shuttle from its Meshy GLB. Requires numpy and the sibling OpenClonk checkout."""
from collections import defaultdict
from pathlib import Path
from struct import pack
import math
import sys

import numpy as np

source = Path(__file__).resolve().parent
sys.path.insert(0, str(source.parents[2] / "openclonk/tools/mesh"))
from glb_to_ogre import build_geometry_chunk, load_glb, pack_chunk as chunk, pack_str, read_accessor

ship = source.parents[1] / "SpaceExplorers.ocf/Space.ocd/Spaceship.ocd"
gltf, data = load_glb(source / "MiningShip.glb")
primitive = gltf["meshes"][0]["primitives"][0]


def attribute(name):
    return np.array(read_accessor(gltf, data, primitive["attributes"][name]))


vertices = np.column_stack((attribute("POSITION") * [114, 110, 114],
                            attribute("NORMAL"), attribute("TEXCOORD_0")))
faces = np.array(read_accessor(gltf, data, primitive["indices"])).reshape(-1, 3)
parts = defaultdict(list)
hull = "AsteroidMiningShuttle"


# Cut the original triangles at the panel seams, interpolating normals and UVs.
def split(poly, axis, bound, sign):
    inside, outside = [], []
    a = poly[-1]
    for b in poly:
        da, db = sign * (a[axis] - bound), sign * (b[axis] - bound)
        if (da < 0) != (db < 0):
            edge = a + (b - a) * (da / (da - db))
            inside.append(edge)
            outside.append(edge)
        (inside if db >= 0 else outside).append(b)
        a = b
    return inside, outside


def emit(poly, bone, material=hull):
    for i in range(1, len(poly) - 1):
        parts[material].append((bone, (poly[0], poly[i], poly[i + 1])))


# Source coordinates in game pixels, Y up and Z towards the viewer.
cuts = {
    "Hatch": [(0, 0, 1), (0, 17.5, -1), (1, -14.6, 1), (1, 7.7, -1), (2, 10, 1)],
    "Aft": [(1, -19.8, -1), (0, -26, -1)],
    "Fore": [(1, -19.8, -1), (0, 26, 1)],
    "Stairs": [(0, 0, 1), (0, 24, -1), (1, -14.6, -1), (2, 15.5, 1)],
    "Jack": [(1, -23.6, -1)],
}
# Clip just the front glazing out of the hull, keeping its original UVs.
# The clockwise outline follows the metal rim in side view.
window = [(24,9), (26,12), (29,14), (37,12), (44,9), (49,5), (53,-1),
          (54,-5), (32,-2), (27,2)]
def separate_glass(face):
    poly = list(vertices[face])
    if max(v[0] for v in poly) < 24 or max(v[2] for v in poly) < 2:
        return [poly]
    scraps = []
    poly, back = split(poly, 2, 2, 1)
    if len(back) >= 3:
        scraps.append(back)
    for (x,y), (u,v) in zip(window, window[1:] + window[:1]):
        if len(poly) < 3:
            break
        poly = [np.append(p[:8], (p[0]-x)*(v-y) - (p[1]-y)*(u-x)) for p in poly]
        poly, outside = split(poly, 8, 0, 1)
        if len(outside) >= 3:
            scraps.append([p[:8] for p in outside])
    emit([p[:8] for p in poly], "Hull", "ShuttleGlass")
    return scraps


for face in faces:
    remaining = separate_glass(face)
    for bone, planes in cuts.items():
        scraps = []
        for poly in remaining:
            if any(all(sign * (p[axis] - value) < 0 for p in poly) for axis, value, sign in planes):
                scraps.append(poly)
                continue
            for plane in planes:
                poly, offcut = split(poly, *plane)
                if len(offcut) >= 3:
                    scraps.append(offcut)
                if len(poly) < 3:
                    break
            emit(poly, bone)
        remaining = scraps
    for poly in remaining:
        emit(poly, "Hull")


def box(bone, material, center, size):
    for axis in range(3):
        for side in (-1, 1):
            normal = np.eye(3)[axis] * side
            right = np.eye(3)[(axis + 1) % 3]
            up = np.cross(normal, right)
            points = [np.r_[center + (normal + x * right + y * up) * size / 2, normal, 0, 0]
                      for x, y in ((-1,-1), (1,-1), (1,1), (-1,1))]
            emit(points, bone, material)


# Recessed airlock with a lit ceiling, threshold and inner door.
box("Hull", "ShuttleSeal", [8.75,-3.45,10.2], [18.2,23,1])
box("Hull", "ShuttleSteel", [8.75,-3.6,11], [12,17,0.6])
box("Hull", "ShuttleSeal", [8.75,-3.6,11.4], [0.5,17,0.3])
for x in (4.9,12.6):
    box("Hull", "ShuttleSeal", [x,0,11.45], [4.8,6,0.3])
    box("Hull", "ShuttleLight", [x,0,11.7], [4,5.2,0.3])
    for y in (-6,-7.4,-8.8):
        box("Hull", "ShuttleSeal", [x,y,11.5], [4.4,0.6,0.3])
for x in (0.4,17.1):
    box("Hull", "ShuttleSeal", [x,-3.45,11.5], [1.2,22.3,3])
    box("Hull", "ShuttleLight", [x,1,13.2], [0.6,9,0.3])
for y in (7.6,-14.5):
    box("Hull", "ShuttleSeal", [8.75,y,11.5], [17.5,1,3])
    box("Hull", "ShuttleLight", [8.75,y,13.2], [11,0.5,0.3])
box("Hatch", "ShuttleSteel", [8.75,-3.45,12.5], [17.4,22.1,1])
box("Hatch", "ShuttleLight", [8.75,1,11.9], [6,3,0.4])

# Short recessed lift nozzles. The rim masks the top of the particle jet.
for x in (-23, 23):
    box("Hull", "ShuttleSeal", [x,-20,0], [10,5,10])
    box("Hull", "ShuttleSteel", [x,-22.3,0], [11,1.4,11])
    box("Hull", "ShuttleSeal", [x,-23.5,0], [10,1,10])

# Cut fixed hinge caps from the original textured surface. These cover the
# joints even while the struts are folding into the underside.
for x in (-35.6, 33.5):
    for face in faces:
        poly = vertices[face].copy()
        if min(abs(poly[:,0] - x)) > 10 or max(poly[:,2]) < 14:
            continue
        poly, _ = split(poly, 2, 14, 1)
        for step in range(16):
            if len(poly) < 3:
                break
            angle = math.tau * step / 16
            nx, ny = math.cos(angle), math.sin(angle)
            poly = [np.append(v[:8], nx * (v[0] - x) + ny * (v[1] + 19.6)) for v in poly]
            poly, _ = split(poly, 8, 4.7, -1)
        for v in poly:
            v[2] += 0.35
        emit([v[:8] for v in poly], "Hull")

bones = {"Hull": (0,0,0), "Hatch": (0,0,18), "Aft": (-35,-19,0),
         "Fore": (35,-19,0), "Stairs": (10,-15,16), "Jack": (-11,-24,0),
         "Pilot": (38,1,2)}
ids = {name: i for i, name in enumerate(bones)}


def ogre(x, y, z):
    return z, y, -x


def header(version):
    return pack("<H", 0x1000) + pack_str("[" + version + "]")


skeleton = header("Serializer_v1.10")
for name, pivot in bones.items():
    skeleton += chunk(0x2000, pack_str(name) + pack("<H7f", ids[name], *ogre(*pivot), 0,0,0,1))
for i in range(1, len(bones)):
    skeleton += chunk(0x3000, pack("<HH", i, 0))


def animation(name, motions):
    tracks = b""
    for bone, motion in motions.items():
        keys = b""
        for step in range(21):
            t = step / 20
            ease = t*t*(3-2*t)
            axis, angle, shift = motion(ease)
            half = math.radians(angle) / 2
            quat = [v * math.sin(half) for v in ogre(*axis)] + [math.cos(half)]
            # Bring the paired struts into the belly bays as they fold.
            depth = 1 - 0.68 * ease if bone in ("Aft", "Fore") else 1
            keys += chunk(0x4110, pack("<11f", t, *quat, *ogre(*shift), depth, 1, 1))
        tracks += chunk(0x4100, pack("<H", ids[bone]) + keys)
    return chunk(0x4000, pack_str(name) + pack("<f", 1) + tracks)


skeleton += animation("OpenHatch", {
    "Hatch": lambda t: ((0,1,0), -112*t, (0,0,2*t)),
})
skeleton += animation("StowGear", {
    "Aft": lambda t: ((0,0,1), 105*t, (3*t,9*t,0)),
    "Fore": lambda t: ((0,0,1), -105*t, (-3*t,9*t,0)),
    "Jack": lambda t: ((0,0,1), 0, (0,15*t,0)),
    "Stairs": lambda t: ((1,0,0), 26*t, (0,25*t,-25*t)),
})
(ship / "Shuttle.skeleton").write_bytes(skeleton)

mesh = pack("<B", 1)
for material, triangles in sorted(parts.items(), key=lambda item: item[0] == "ShuttleGlass"):
    unique = {}
    indices = []
    for bone, triangle in triangles:
        for v in triangle:
            indices.append(unique.setdefault((ids[bone], *v), len(unique)))
    pos, normals, uv = [], [], []
    weights = bytearray()
    for vertex, index in unique.items():
        pos.append(ogre(*vertex[1:4]))
        normals.append(ogre(*vertex[4:7]))
        uv.append(vertex[7:])
        weights += pack("<IHf", index, vertex[0], 1.0)
    sub = pack_str(material) + pack("<BIB", 0, len(indices), 0) + np.array(indices, "<u2").tobytes()
    sub += build_geometry_chunk(pos, normals, uv) + chunk(0x4010, pack("<H", 4))
    mesh += chunk(0x4000, sub + chunk(0x4100, weights))
mesh += chunk(0x6000, pack_str("Shuttle.skeleton"))
mesh += chunk(0x9000, pack("<7f", -35,-35,-57,35,35,57,72))
(ship / "Graphics.mesh").write_bytes(header("MeshSerializer_v1.41") + chunk(0x3000, mesh))

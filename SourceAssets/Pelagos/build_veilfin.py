"""Build the Meshy Veilfin for OpenClonk. Run with Python 3 with NumPy and Pillow."""
import math
from pathlib import Path
from struct import pack
import sys

import numpy as np
from skins import bake

src = Path(__file__).resolve().parent
sys.path.insert(0, str(src.parents[2] / "openclonk/tools/mesh"))
from glb_to_ogre import build_geometry_chunk, load_glb, pack_chunk as chunk, pack_str, read_accessor

dest = src.parents[1] / "SpaceExplorers.ocf/PelagiosV.ocs/Veilfin.ocd"
dest.mkdir(exist_ok=True)
gltf, data = load_glb(src / "Veilfin.glb")
prim = gltf["meshes"][0]["primitives"][0]


def attribute(name):
    return np.array(read_accessor(gltf, data, prim["attributes"][name]))


def ogre(points):
    # The reference faces right. Ogre -Z is screen right in OpenClonk.
    return points[:, [2, 1, 0]] * [1, 1, -1]


pos = attribute("POSITION") * 30
normals = attribute("NORMAL")
uv = attribute("TEXCOORD_0")
indices = np.array(read_accessor(gltf, data, prim["indices"]), dtype="<u2")
bake(dest, pos, uv, indices)
view = gltf["bufferViews"][gltf["images"][0]["bufferView"]]
start = view.get("byteOffset", 0)
(dest / "Veilfin.png").write_bytes(data[start:start + view["byteLength"]])

# Each successive joint adds a delayed bend to the previous one.
bones = [("Head", 4), ("Spine", 1), ("Peduncle", -4), ("Tail", -9)]
skeleton = pack("<H", 0x1000) + pack_str("[Serializer_v1.10]")
tracks = b""
for i, (name, x) in enumerate(bones):
    dz = bones[i-1][1] - x if i else -x
    skeleton += chunk(0x2000, pack_str(name) + pack("<H7f", i, 0,0,dz, 0,0,0,1))
    keys = b""
    for step in range(33):
        phase = math.tau * step / 32 - i * 0.94
        yaw = math.radians([5, 13, 22, 28][i] * math.sin(phase)) / 2
        pitch = math.radians([2, 5, 8, 11][i] * math.cos(phase)) / 2
        q = (math.sin(pitch) * math.cos(yaw), math.sin(yaw) * math.cos(pitch),
             -math.sin(yaw) * math.sin(pitch), math.cos(pitch) * math.cos(yaw))
        keys += chunk(0x4110, pack("<8f", step / 32, *q, 0,0,0))
    tracks += chunk(0x4100, pack("<H", i) + keys)
for i in range(1, len(bones)):
    skeleton += chunk(0x3000, pack("<HH", i, i-1))
skeleton += chunk(0x4000, pack_str("Swim") + pack("<f", 1) + tracks)
(dest / "Veilfin.skeleton").write_bytes(skeleton)

# Blend adjacent bone weights through the fins as well as the body.
weights = bytearray()
for i, (x, y, z) in enumerate(pos):
    joint = np.interp(x, [-12,-7,-1,4], [3,2,1,0])
    for k in range(len(bones)):
        weight = 1 - abs(k - joint)
        if weight > 0:
            weights += pack("<IHf", i, k, weight)
sub = pack_str("PelagosVeilfin") + pack("<BIB", 0, len(indices), 0) + indices.tobytes()
sub += build_geometry_chunk(ogre(pos), ogre(normals), uv)
sub += chunk(0x4010, pack("<H", 4)) + chunk(0x4100, weights)
mesh = b"\1" + chunk(0x4000, sub) + chunk(0x6000, pack_str("Veilfin.skeleton"))
mesh += chunk(0x9000, pack("<7f", -8,-8.5,-15,8,8.5,15,20))
(dest / "Graphics.mesh").write_bytes(pack("<H", 0x1000) + pack_str("[MeshSerializer_v1.41]") + chunk(0x3000, mesh))
print(len(indices) // 3, "triangles")

"""Rig the textured Meshy fish and export three Ogre clips. Requires numpy."""
from pathlib import Path
from struct import pack
from math import sin, cos, tau, radians
import sys

import numpy as np

src = Path(__file__).resolve().parent
sys.path.insert(0, str(src.parents[2] / "openclonk/tools/mesh"))
from glb_to_ogre import build_geometry_chunk, load_glb, pack_chunk as chunk, pack_str, read_accessor

dest = src.parents[1] / "SpaceExplorers.ocf/PelagiosV.ocs/ExplosiveFish.ocd"
gltf, data = load_glb(src / "ExplosiveFish.glb")
prim = gltf["meshes"][0]["primitives"][0]


def attribute(key):
    return np.array(read_accessor(gltf, data, prim["attributes"][key]))


# The mouth faces +Z. Turn the whole fish to face screen right (-Z in Ogre).
pos = attribute("POSITION") * [-24, 24, -24]
normal = attribute("NORMAL") * [-1, 1, -1]
uv = attribute("TEXCOORD_0")
indices = np.array(read_accessor(gltf, data, prim["indices"]), dtype="<u2")
view = gltf["bufferViews"][gltf["images"][0]["bufferView"]]
offset = view.get("byteOffset", 0)
assert gltf["images"][0]["mimeType"] == "image/png"
(dest / "Scales.png").write_bytes(data[offset:offset + view["byteLength"]])

# Separate the face and belly so the eyes can widen without distorting the tail.
joints = [("Body", 0, 0), ("Tail", 0, 6), ("Eyes", 3.8, -7), ("Belly", -1, 0)]
skeleton = pack("<H", 0x1000) + pack_str("[Serializer_v1.10]")
for i, (name, y, z) in enumerate(joints):
    skeleton += chunk(0x2000, pack_str(name) + pack("<H7f", i, 0,y,z, 0,0,0,1))
for i in range(1, len(joints)):
    skeleton += chunk(0x3000, pack("<HH", i, 0))


def keyframe(name, clip, t):
    excited = clip == "Pursuit"
    puff = t*t*(3-2*t) if clip == "Inflate" else 0
    beat = sin(tau*t)
    pitch = yaw = shift = 0
    scale = [1, 1, 1]
    if name == "Body":
        yaw = (10 if excited else 5) * beat
        pitch = (8 if excited else 3) * cos(tau*t)
        scale = [1 + .27*puff] * 3
    elif name == "Tail":
        yaw = (34 if excited else 22) * sin(tau*t - 1)
    elif name == "Eyes" and clip != "Swim":
        scale = [1.14, 1.3 + .13*beat, 1.12]
        shift = .45
    elif name == "Belly":
        scale = [1 + .52*puff, 1 + .82*puff + .055*beat, 1 + .38*puff]
        shift = -2*puff
    a, b = radians(pitch)/2, radians(yaw)/2
    quat = (sin(a)*cos(b), cos(a)*sin(b), -sin(a)*sin(b), cos(a)*cos(b))
    return chunk(0x4110, pack("<11f", t, *quat, 0, shift, 0, *scale))


for clip in ["Swim", "Pursuit", "Inflate"]:
    tracks = b""
    for i, (name, _, _) in enumerate(joints):
        keys = b"".join(keyframe(name, clip, k/24) for k in range(25))
        tracks += chunk(0x4100, pack("<H", i) + keys)
    skeleton += chunk(0x4000, pack_str(clip) + pack("<f", 1) + tracks)
(dest / "Puffer.skeleton").write_bytes(skeleton)

weights = bytearray()
for i, (x, y, z) in enumerate(pos):
    tail = np.clip((z-5)/4, 0, 1)
    eyes = np.clip((-z-4)/3, 0, 1) * np.clip(y/3, 0, 1)
    belly = np.clip(-y/5, 0, 1) * (1-tail)
    for joint, weight in enumerate([1-tail-eyes-belly, tail, eyes, belly]):
        if weight > 0:
            weights += pack("<IHf", i, joint, weight)
sub = pack_str("PelagiosPuffer") + pack("<BIB", 0, len(indices), 0) + indices.tobytes()
sub += build_geometry_chunk(pos, normal, uv)
sub += chunk(0x4010, pack("<H", 4)) + chunk(0x4100, weights)
mesh = b"\1" + chunk(0x4000, sub) + chunk(0x6000, pack_str("Puffer.skeleton"))
mesh += chunk(0x9000, pack("<7f", -12,-11,-11,12,11,11,18))
(dest / "Graphics.mesh").write_bytes(pack("<H", 0x1000) + pack_str("[MeshSerializer_v1.41]") + chunk(0x3000, mesh))
print(len(indices) // 3, "triangles")

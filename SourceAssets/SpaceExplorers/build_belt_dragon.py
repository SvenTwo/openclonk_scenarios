"""Convert the Meshy dragon to a side-view boss with two articulated wings."""
from struct import pack
from io import BytesIO
from PIL import Image
import numpy as np
from export_static import src, load_glb, read_accessor, pack_chunk, pack_str, build_geometry_chunk

dest = src.parents[1] / "SpaceExplorers.ocf/AsteroidBelt.ocs/BeltBoss.ocd"
doc, buf = load_glb(src / "BeltDragon.glb")
prim = doc["meshes"][0]["primitives"][0]

def attr(name):
    return np.array(read_accessor(doc, buf, prim["attributes"][name]))

p = attr("POSITION")
p -= (p.max(0) + p.min(0)) / 2
p *= 285 / np.ptp(p[:, 2])
indices = np.array(read_accessor(doc, buf, prim["indices"]), dtype="<u2")

# The membranes are above the shoulders. Blend towards the rigid spine
# at the roots and keep the helmet, horns and feet on the body bone.
weights = bytearray()
for i, (x, y, z) in enumerate(p):
    w = np.clip((abs(x) - 11) / 16, 0, 1) if y > -20 and abs(z - 20) < 31 else 0
    if w < 1:
        weights += pack("<IHf", i, 0, 1-w)
    if w > 0:
        weights += pack("<IHf", i, 1 if x < 0 else 2, w)
skeleton = pack("<H", 0x1000) + pack_str("[Serializer_v1.10]")
for i, name in enumerate(("Spine", "Port", "Starboard")):
    pivot = [0, -15, 15][i]
    skeleton += pack_chunk(0x2000, pack_str(name) + pack("<H7f", i, pivot, -17 if i else 0, 0, 0, 0, 0, 1))
for i in (1, 2):
    skeleton += pack_chunk(0x3000, pack("<HH", i, 0))
(dest / "Dragon.skeleton").write_bytes(skeleton)



def texture(name):
    view = doc["bufferViews"][doc["images"][0]["bufferView"]]
    start = view.get("byteOffset", 0)
    # Native game textures: avoid loading two 2K atlases for a 285 px enemy.
    size = 512 if name == "Head.png" else 1024
    with Image.open(BytesIO(buf[start:start + view["byteLength"]])) as atlas:
        atlas.thumbnail((size, size), Image.Resampling.LANCZOS)
        atlas.save(dest / name)


def part(name, vertices, normals, uv, faces, binding):
    sub = pack_str(name) + pack("<BIB", 0, faces.size, 0) + faces.astype("<u2").tobytes()
    sub += build_geometry_chunk(vertices, normals, uv)
    sub += pack_chunk(0x4010, pack("<H", 4)) + pack_chunk(0x4100, binding)
    return pack_chunk(0x4000, sub)


# Keep the metal collar. Replace the painted face with glass around a real head.
texture("Dragon.png")
faces = indices.reshape(-1, 3)
glass = p[faces, 2].mean(axis=1) > 112
center = np.array([0, -38, 116])
p += (p - center) * np.clip((p[:, 2:3] - 88) / 19, 0, 1) * .33
mesh = bytes([1]) + part("BeltDragon", p, attr("NORMAL"), attr("TEXCOORD_0"), faces[~glass], weights)
# Project fractures onto the curved surface at the boss's fixed 23-degree yaw.
angle = np.radians(23)
u = (p - center) @ [np.sin(angle), 0, -np.cos(angle)]
uv = np.column_stack((u, center[1] - p[:, 1])) / 76 + .5
visor = part("BeltVisor0", p, attr("NORMAL"), uv, faces[glass], weights)

doc, buf = load_glb(src / "BeltHead.glb")
prim = doc["meshes"][0]["primitives"][0]
texture("Head.png")
head = attr("POSITION")
head -= (head.min(0) + head.max(0)) / 2
head *= 59 / np.ptp(head[:, 2])
head += center + [0, 0, 3]
rigid = b"".join(pack("<IHf", i, 0, 1.) for i in range(len(head)))
triangles = np.array(read_accessor(doc, buf, prim["indices"]))
mesh += part("BeltHead", head, attr("NORMAL"), attr("TEXCOORD_0"), triangles, rigid)
mesh += visor + pack_chunk(0x6000, pack_str("Dragon.skeleton"))
bounds = np.vstack((p, head))
mesh += pack_chunk(0x9000, pack("<7f", *bounds.min(0), *bounds.max(0), np.linalg.norm(bounds, axis=1).max()))
(dest / "Graphics.mesh").write_bytes(pack("<H", 0x1000) + pack_str("[MeshSerializer_v1.41]") + pack_chunk(0x3000, mesh))

"""Convert a textured Meshy GLB to a static OpenClonk mesh."""
from pathlib import Path
from struct import pack
import sys
import numpy as np

src = Path(__file__).resolve().parent
sys.path.insert(0, str(src.parents[2] / "openclonk/tools/mesh"))
from glb_to_ogre import build_geometry_chunk, load_glb, pack_chunk, pack_str, read_accessor

def export(source, dest, material, height, mesh_file, texture_file, polar_material=None):
    gltf, data = load_glb(source)
    prim = gltf["meshes"][0]["primitives"][0]

    def attr(name):
        return np.array(read_accessor(gltf, data, prim["attributes"][name]))

    def front(v):
        return v[:, [2, 1, 0]] * [1, 1, -1]


    pos = front(attr("POSITION"))
    pos -= (pos.min(axis=0) + pos.max(axis=0)) / 2
    pos *= height / np.ptp(pos[:, 1])
    indices = np.array(read_accessor(gltf, data, prim["indices"]), dtype="<u2")
    groups = [(material, indices)]
    if polar_material:
        # Keep the water UVs under the ice. Split along existing triangle edges.
        faces = indices.reshape(-1, 3)
        ice = np.abs(pos[faces, 1]).min(axis=1) > height * 0.45
        groups = [(material, faces[~ice].ravel()), (polar_material, faces[ice].ravel())]
    geometry = build_geometry_chunk(pos, front(attr("NORMAL")), attr("TEXCOORD_0"))
    mesh = bytes([0])
    for name, group in groups:
        sub = pack_str(name) + pack("<BIB", 0, len(group), 0) + group.tobytes()
        sub += geometry + pack_chunk(0x4010, pack("<H", 4))
        mesh += pack_chunk(0x4000, sub)
    mesh += pack_chunk(0x9000, pack("<7f", *pos.min(axis=0), *pos.max(axis=0), np.linalg.norm(pos, axis=1).max()))
    (dest / mesh_file).write_bytes(pack("<H", 0x1000) + pack_str("[MeshSerializer_v1.41]") + pack_chunk(0x3000, mesh))
    view = gltf["bufferViews"][gltf["images"][0]["bufferView"]]
    start = view.get("byteOffset", 0)
    texture = data[start:start + view["byteLength"]]
    (dest / texture_file).write_bytes(texture)
    print(len(indices) // 3, "triangles")
    return texture

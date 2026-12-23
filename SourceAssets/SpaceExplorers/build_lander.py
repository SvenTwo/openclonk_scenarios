"""Convert the Meshy lunar module to a static OpenClonk mesh."""
from pathlib import Path
from struct import pack
import sys
from io import BytesIO
from PIL import Image
import numpy as np

src = Path(__file__).resolve().parent
sys.path.insert(0, str(src.parents[2] / "openclonk/tools/mesh"))
from glb_to_ogre import build_geometry_chunk, load_glb, pack_chunk, pack_str, read_accessor

dest = src.parents[1] / "SpaceExplorers.ocf/Space.ocd/Lander.ocd"


def export(version, material, mesh_file, texture_file):
    gltf, data = load_glb(src / f"LanderV{version}.glb")
    prim = gltf["meshes"][0]["primitives"][0]


    def attr(name):
        return np.array(read_accessor(gltf, data, prim["attributes"][name]))


    def front(v):
        return v[:, [2, 1, 0]] * [1, 1, -1]


    pos = front(attr("POSITION"))
    pos -= (pos.min(axis=0) + pos.max(axis=0)) / 2
    pos *= 62 / np.ptp(pos[:, 1])
    indices = np.array(read_accessor(gltf, data, prim["indices"]), dtype="<u2")
    sub = pack_str(material) + pack("<BIB", 0, len(indices), 0) + indices.tobytes()
    sub += build_geometry_chunk(pos, front(attr("NORMAL")), attr("TEXCOORD_0"))
    sub += pack_chunk(0x4010, pack("<H", 4))
    mesh = b"\0" + pack_chunk(0x4000, sub)
    mesh += pack_chunk(0x9000, pack("<7f", *pos.min(axis=0), *pos.max(axis=0), np.linalg.norm(pos, axis=1).max()))
    (dest / mesh_file).write_bytes(pack("<H", 0x1000) + pack_str("[MeshSerializer_v1.41]") + pack_chunk(0x3000, mesh))
    view = gltf["bufferViews"][gltf["images"][0]["bufferView"]]
    start = view.get("byteOffset", 0)
    texture = data[start:start + view["byteLength"]]
    (dest / texture_file).write_bytes(texture)
    if version == 2:
        # Pack the chroma key from the GLB into OpenClonk's owner overlay.
        rgb = np.asarray(Image.open(BytesIO(texture)).convert("RGB"), dtype=np.int16)
        r, g, b = rgb.transpose(2, 0, 1)
        coverage = np.clip((np.minimum(r, b) - g - 10) * 7, 0, 255)
        intensity = np.where(coverage > 0, np.minimum(np.maximum(r, b) + 30, 255), 255)
        overlay = np.stack([intensity]*3 + [coverage], axis=2)
        Image.fromarray(overlay.astype(np.uint8)).save(dest / "Stripes.png")
    print(len(indices) // 3, "triangles")


export(1, "ExplorerLander", "GraphicsV1.mesh", "Lander.jpg")
export(2, "ExplorerLanderV2", "Graphics.mesh", "LanderV2.jpg")

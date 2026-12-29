"""Convert a textured Meshy GLB to a static OpenClonk mesh."""
from pathlib import Path
from struct import pack
import sys
import numpy as np

src = Path(__file__).resolve().parent
sys.path.insert(0, str(src.parents[2] / "openclonk/tools/mesh"))
from glb_to_ogre import build_geometry_chunk, load_glb, pack_chunk, pack_str, read_accessor

def cloud_shell(pos, indices):
    # Map longitude and latitude independently of the surface texture atlas.
    normals = pos / np.linalg.norm(pos, axis=1, keepdims=True)
    u = np.arctan2(normals[:, 2], normals[:, 0]) / (2*np.pi) + 0.5
    v = np.arccos(normals[:, 1]) / np.pi
    # Triangles crossing the date line need a second copy of their low-U vertices.
    faces = indices.reshape(-1, 3).copy()
    seam = (np.ptp(u[faces], axis=1) > 0.5)[:, None] & (u[faces] < 0.5)
    extra, remap = np.unique(faces[seam], return_inverse=True)
    faces[seam] = len(pos) + remap
    verts = np.r_[np.arange(len(pos)), extra]
    uv = np.column_stack((u[verts], v[verts]))
    uv[len(pos):, 0] += 1
    return faces.ravel(), build_geometry_chunk(pos[verts] * 1.012, normals[verts], uv)


def export(source, dest, material, height, mesh_file, texture_file, polar_material=None, cloud_material=None, width=None, extra_crown=None):
    gltf, data = load_glb(source)
    prim = gltf["meshes"][0]["primitives"][0]

    def attr(name):
        return np.array(read_accessor(gltf, data, prim["attributes"][name]))

    def front(v):
        return v[:, [2, 1, 0]] * [1, 1, -1]


    pos = front(attr("POSITION"))
    pos -= (pos.min(axis=0) + pos.max(axis=0)) / 2
    pos *= height / np.ptp(pos[:, 1])
    normals = front(attr("NORMAL"))
    def twist(points, directions):
        # Keep the two crossed trunks slender all the way to the fork.
        # Ease back to full spread in the crown so the leaves stay broad.
        u = np.clip((points[:, 1] / height + .22) / .42, 0, 1)
        # Hanging sprays reach down beside the stem. Preserve their size.
        outer = np.linalg.norm(points[:, [0, 2]], axis=1) / height
        u = np.maximum(u, np.clip((outer - .32) / .15, 0, 1))
        radius = .28 + .72 * u**2 * (3 - 2*u)
        points[:, [0, 2]] *= radius[:, None]
        directions[:, [0, 2]] /= radius[:, None]
        directions /= np.linalg.norm(directions, axis=1, keepdims=True)

        # Sweep the outer twigs out of the original plane. Rotate normals
        # with their branches, leaving the foot of the trunk unchanged.
        angle = np.clip(points[:, 1] / height + .42, 0, 1) * (
            .55 * np.sin(points[:, 2] / 9) + .85 * points[:, 1] / height)
        for vectors in (points, directions):
            x, z = vectors[:, 0].copy(), vectors[:, 2].copy()
            vectors[:, 0] = x * np.cos(angle) - z * np.sin(angle)
            vectors[:, 2] = z * np.cos(angle) + x * np.sin(angle)

    if extra_crown:
        # Anchor an asymmetric crown at the trunk before applying random yaw.
        base = pos[pos[:, 1] < -height * 0.45]
        pos[:, [0, 2]] -= base[:, [0, 2]].mean(axis=0)
        original = pos.copy()
        twist(pos, normals)
    if width:
        factor = width / np.ptp(pos[:, 2])
        pos[:, 2] *= factor
        normals[:, 2] /= factor
        normals /= np.linalg.norm(normals, axis=1, keepdims=True)
    indices = np.array(read_accessor(gltf, data, prim["indices"]), dtype="<u2")
    groups = [(material, indices)]
    if polar_material:
        # Keep the water UVs under the ice. Split along existing triangle edges.
        faces = indices.reshape(-1, 3)
        ice = np.abs(pos[faces, 1]).min(axis=1) > height * 0.45
        groups = [(material, faces[~ice].ravel()), (polar_material, faces[ice].ravel())]
    bindings = []
    if extra_crown:
        import willow
        bindings.append(willow.rig_sprays(gltf, data, original, pos, attr("TEXCOORD_0"), indices, 1))
    geometry = build_geometry_chunk(pos, normals, attr("TEXCOORD_0"))
    parts = [(name, group, geometry) for name, group in groups]
    if cloud_material:
        parts.append((cloud_material, *cloud_shell(pos, indices)))
        pos *= 1.012
    if extra_crown:
        # Bring in the second willow's fork at right angles. Nest its lower
        # trunk inside the first, spreading the limbs above the fork.
        other, bark, scale, sign = extra_crown
        tree, buf = load_glb(other)
        branch = tree["meshes"][0]["primitives"][0]
        def values(key):
            return np.array(read_accessor(tree, buf, branch["attributes"][key]))
        limbs = values("POSITION")
        limbs -= (limbs.min(0) + limbs.max(0)) / 2
        limbs *= height / np.ptp(limbs[:, 1])
        root = limbs[limbs[:, 1] < -height * 0.45]
        limbs[:, [0, 2]] -= root[:, [0, 2]].mean(axis=0)
        limbs[:, [0, 2]] *= sign
        limbs[:, 1] += height / 2
        limbs *= scale
        limbs[:, 1] -= height / 2 - 1
        n = values("NORMAL")
        n[:, [0, 2]] *= sign
        original = limbs.copy()
        twist(limbs, n)
        faces = np.array(read_accessor(tree, buf, branch["indices"]), dtype="<u2")
        bindings.append(willow.rig_sprays(tree, buf, original, limbs, values("TEXCOORD_0"), faces, 2))
        parts.append((bark, faces, build_geometry_chunk(limbs, n, values("TEXCOORD_0"))))
        pos = np.vstack((pos, limbs))
    mesh = bytes([int(bool(bindings))])
    for index, (name, group, geometry) in enumerate(parts):
        sub = pack_str(name) + pack("<BIB", 0, len(group), 0) + group.tobytes()
        sub += geometry + pack_chunk(0x4010, pack("<H", 4))
        if bindings:
            sub += bindings[index]
        mesh += pack_chunk(0x4000, sub)
    if bindings:
        (dest / "Willow.skeleton").write_bytes(willow.skeleton())
        mesh += pack_chunk(0x6000, pack_str("Willow.skeleton"))
    mesh += pack_chunk(0x9000, pack("<7f", *pos.min(axis=0), *pos.max(axis=0), np.linalg.norm(pos, axis=1).max()))
    (dest / mesh_file).write_bytes(pack("<H", 0x1000) + pack_str("[MeshSerializer_v1.41]") + pack_chunk(0x3000, mesh))
    view = gltf["bufferViews"][gltf["images"][0]["bufferView"]]
    start = view.get("byteOffset", 0)
    texture = data[start:start + view["byteLength"]]
    (dest / texture_file).write_bytes(texture)
    print(sum(len(part[1]) for part in parts) // 3, "triangles")
    return texture

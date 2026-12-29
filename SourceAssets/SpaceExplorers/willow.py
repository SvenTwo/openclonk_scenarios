"""Two independently wind-driven willow crowns on a fixed trunk."""
from io import BytesIO
from struct import pack

import numpy as np
from PIL import Image
from glb_to_ogre import pack_chunk, pack_str


def skeleton():
    data = pack("<H", 0x1000) + pack_str("[Serializer_v1.10]")
    for i, name in enumerate(("Trunk", "Leaves", "Sprays")):
        data += pack_chunk(0x2000, pack_str(name) + pack("<H7f", i, 0, 0, 0, 0, 0, 0, 1))
    for i in (1, 2):
        data += pack_chunk(0x3000, pack("<HH", i, 0))
    return data


def weights(gltf, data, vertices, uv, indices, bone):
    # Orange sprays and their neutral matte occupy the same thin triangles.
    # Sample inside each face since its corners often land outside the leaves.
    view = gltf["bufferViews"][gltf["images"][0]["bufferView"]]
    start = view.get("byteOffset", 0)
    with Image.open(BytesIO(data[start:start + view["byteLength"]])) as image:
        rgb = np.asarray(image, dtype=float)
    faces = indices.reshape(-1, 3)
    samples = uv[faces].mean(axis=1)
    x, y = (np.clip(samples, 0, .99999) * rgb.shape[1::-1]).astype(int).T
    red, green, blue = rgb[y, x, :3].T
    leaf = (red > 165) | (blue > red * .65)

    # Weld UV seams for skinning. Fade motion into the supporting twigs
    # over a few edge rings without moving the foot of the tree.
    points, remap = np.unique(vertices.round(4), axis=0, return_inverse=True)
    remap = remap.ravel()
    corners = remap[faces]
    edges = np.unique(np.vstack([corners[:, [i, (i+1)%3]] for i in range(3)]), axis=0)
    count = np.bincount(corners.ravel(), minlength=len(points))
    sway = np.bincount(corners[leaf].ravel(), minlength=len(points)) / np.maximum(count, 1)
    src, dst = edges.T
    for _ in range(4):
        neighbor = np.bincount(src, weights=sway[dst], minlength=len(points))
        sway = .5 * sway + .5 * neighbor / np.maximum(1, np.bincount(src, minlength=len(points)))
    sway = np.clip(sway * 1.5, 0, 1)
    # Clamp out any atlas bleed onto the lower trunk.
    sway *= np.clip((points[:, 1] + 19) / 9, 0, 1)
    data = bytearray()
    for i, weight in enumerate(sway[remap]):
        if weight < 1:
            data += pack("<IHf", i, 0, 1 - weight)
        if weight > 0:
            data += pack("<IHf", i, bone, weight)
    return pack_chunk(0x4100, bytes(data))

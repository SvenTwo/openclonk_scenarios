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


def rig_sprays(gltf, data, original, vertices, uv, indices, bone):
    """Straighten the hanging sprays in place and return their wind weights."""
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

    # UV seams duplicate vertices. Weld them before finding connected sprays
    # so both sides of each hanging leaf bend together.
    points, first, remap = np.unique(original.round(4), axis=0, return_index=True, return_inverse=True)
    remap = remap.ravel()
    neighbors = {}
    for face in remap[faces[leaf]]:
        for vertex in face:
            neighbors.setdefault(vertex, set()).update(face)

    sway = np.zeros(len(points))
    correction = np.zeros((len(points), 2))
    while neighbors:
        pending = [next(iter(neighbors))]
        group = []
        while pending:
            vertex = pending.pop()
            if vertex in neighbors:
                group.append(vertex)
                pending.extend(neighbors.pop(vertex))

        # Keep the top of the spray and the supporting bark completely fixed.
        # A common bend angle gives longer leaves a wider arc.
        y = points[group, 1]
        drop = y.max() - y
        anchor = max(1.5, 0.15 * drop.max())
        free = np.maximum(drop - anchor, 0)
        sway[group] = np.minimum(free / 12, 1)

        # Move each spray with its branch tip, without applying the varying
        # trunk taper or twist down its length. Remove the original lean in
        # both axes so gravity stays vertical at any tree rotation.
        if drop.max() > 2.5:
            flat = points[group][:, [0, 2]]
            moved = vertices[first[group]][:, [0, 2]]
            offset = moved - flat
            top = offset[drop <= anchor].mean(axis=0)
            centered = drop - drop.mean()
            slope = (centered @ flat) / (centered @ free)
            correction[group] = offset - top + free[:, None] * slope

    vertices[:, [0, 2]] -= correction[remap]
    data = bytearray()
    for i, weight in enumerate(sway[remap]):
        if weight < 1:
            data += pack("<IHf", i, 0, 1 - weight)
        if weight > 0:
            data += pack("<IHf", i, bone, weight)
    return pack_chunk(0x4100, bytes(data))

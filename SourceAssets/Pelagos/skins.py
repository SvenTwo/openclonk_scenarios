"""Bake procedural markings in fish coordinates onto the GLB's UV islands."""
import numpy as np
from PIL import Image


def bake(dest, pos, uv, indices):
    size = 1024
    atlas = np.zeros((size, size, 3), dtype=np.float32)
    # Rasterize rest coordinates so markings stay continuous across UV seams.
    for tri in indices.reshape(-1, 3):
        points = uv[tri] * size - .5
        a, b, c = points
        m = np.column_stack((b-a, c-a))
        if abs(np.linalg.det(m)) < .001:
            continue
        x0, y0 = np.maximum(0, np.floor(points.min(axis=0)).astype(int))
        x1, y1 = np.minimum(size, np.ceil(points.max(axis=0)).astype(int)+1)
        yy, xx = np.mgrid[y0:y1, x0:x1]
        u, v = np.linalg.inv(m) @ np.array([xx.ravel()-a[0], yy.ravel()-a[1]])
        mask = (u >= 0) & (v >= 0) & (u+v <= 1)
        atlas[yy.ravel()[mask], xx.ravel()[mask]] = np.stack([1-u-v, u, v], axis=1)[mask] @ pos[tri]
    for _ in range(5):
        for axis in [0, 1]:
            for offset in [-1, 1]:
                empty = ~atlas.any(axis=2)
                atlas[empty] = np.roll(atlas, offset, axis=axis)[empty]

    x, y, z = atlas.transpose(2, 0, 1)
    h = y + 2.3 + x * .06
    iris = np.hypot(x-12.2, y+3.2)
    for name, back, belly, glow in [
        ("Lightning", [14,35,97], [39,159,197], [255,226,19]),
        ("Red", [109,5,44], [255,92,42], [255,211,130]),
        ("Dark", [12,7,32], [59,42,104], [98,244,233]),
    ]:
        blend = np.clip(.5-h/7, 0, 1)[..., None]
        rgb = back*(1-blend) + belly*blend
        # Iridescent scales, radiating fin rays and a line of luminous spots.
        scales = np.cos(x*6 + np.cos(h*7)) * np.cos(h*7)
        rays = np.sin(22*np.arctan2(h, x-5))
        rgb *= (1 + np.where(abs(h) < 2.8, scales*.12, rays*.27))[..., None]
        dots = ((x % 1.6)-.8)**2 + (h-1.15)**2 < .14
        rgb[dots] = glow
        if name == "Lightning":
            bolt = np.interp(x, [-15,-7,-3,-2,1,2,5,6,11], [-1,1,-.6,1,-1,1,-1,1,0])
            rgb[(x < 11) & (abs(h-bolt) < .84)] = glow
            rgb[(x < 8) & (abs(h+.8*x-1) < .36)] = glow
        rgb[iris < 1.74] = glow
        rgb[iris < 1.23] = [5,8,28]
        rgb[(x-12.62)**2 + (y+2.74)**2 < .16] = [244,255,255]
        Image.fromarray(rgb.clip(0,255).astype(np.uint8)).save(dest / (name+".png"))

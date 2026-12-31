"""Fixed-camera raster check for prepared FCE resources."""
import struct
import zlib
import numpy as np
from mesh import decode

def png(path, pixels):
    def chunk(tag, data):
        return struct.pack(">I", len(data)) + tag + data + struct.pack(">I", zlib.crc32(tag + data))
    height, width, _ = pixels.shape
    rows = b"".join(b"\0" + row.tobytes() for row in pixels)
    path.write_bytes(b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", struct.pack(">2I5B", width, height, 8, 2, 0, 0, 0))
                     + chunk(b"IDAT", zlib.compress(rows, level=8)) + chunk(b"IEND", b""))


def norm(vec):
    return vec / np.maximum(1e-10, np.linalg.norm(vec, axis=-1, keepdims=True))


def draw(parts, atlas, front, width, height, pixels):
    camera = norm(np.array(front))
    horizontal = norm(np.cross([0., 1., 0.], camera))
    vertical = np.cross(camera, horizontal)
    paint = np.zeros((height, width, 3), dtype=np.uint8)
    paint[:] = [31, 38, 48]
    depth = np.full((height, width), -np.inf)
    light = norm(np.array([-.42, .92, .65]))
    for part in parts:
        position, normals, words, uv = decode(part)
        world = position + part[1]
        screen = np.column_stack((width*.5 + world @ horizontal*pixels,
                                  height*.52 - world @ vertical*pixels,
                                  world @ camera))
        for i, indices in enumerate(words[:,1:4]):
            pts = screen[indices]
            x0,y0 = np.maximum(0,np.floor(pts[:,:2].min(0)).astype(int))
            x1,y1 = np.minimum([width,height],np.ceil(pts[:,:2].max(0)).astype(int))
            if x0 >= x1 or y0 >= y1:
                continue
            a, b, c = pts
            u, v = b[:2]-a[:2], c[:2]-a[:2]
            det = u[0]*v[1]-u[1]*v[0]
            if abs(det) < 1e-5:
                continue
            yy,xx = np.mgrid[y0:y1,x0:x1] + .5
            px,py = xx-a[0], yy-a[1]
            j = (px*v[1]-py*v[0])/det
            k = (u[0]*py-u[1]*px)/det
            h = 1-j-k
            z = h*a[2] + j*b[2] + k*c[2]
            target = depth[y0:y1,x0:x1]
            cover = (h>=0)&(j>=0)&(k>=0)&(z>target)
            if not cover.any():
                continue
            weight = np.stack((h[cover],j[cover],k[cover]), axis=-1)
            coords = weight @ uv[i]
            tx = np.clip((coords[:,0]*atlas.shape[1]).astype(int), 0, atlas.shape[1]-1)
            ty = np.clip(((1-coords[:,1])*atlas.shape[0]).astype(int), 0, atlas.shape[0]-1)
            colour = atlas[ty,tx,:3]
            # Flat compositing uses a neutral backing for alpha-tagged material.
            diffuse = .63 + .37*np.abs(norm(weight @ normals[indices]) @ light)
            paint[y0:y1,x0:x1][cover] = (colour*diffuse[:,None]).clip(0,255).astype(np.uint8)
            target[cover] = z[cover]
    return paint, np.isfinite(depth)



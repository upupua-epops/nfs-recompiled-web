"""Protected areas of the source texture atlas."""
import numpy as np
from mesh import decode

def used_pixels(old, size, margin=4):
    occupied=np.zeros((size,size), dtype=bool)
    for part in old:
        uv=decode(part)[3]
        for tri in uv*size:
            x0,y0=np.maximum(0,np.floor(tri.min(0)).astype(int)-1)
            x1,y1=np.minimum(size,np.ceil(tri.max(0)).astype(int)+1)
            if x0<x1 and y0<y1:
                occupied[y0:y1,x0:x1]=True
    bound=np.zeros_like(occupied)
    for dy in range(-margin,margin+1):
        for dx in range(-margin,margin+1):
            bound |= np.roll(occupied,(dy,dx),(0,1))
    bound[:margin]=bound[-margin:]=True
    bound[:,:margin]=bound[:,-margin:]=True
    return bound


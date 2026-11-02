"""Read-only CPU reference for the proposed square/BOTH/16-bit mip subset.

Not wired into Glide or the renderer. Raw host levels are contiguous, largest
first. Virtual TMU token sizes and hardware texture-memory padding are separate.
Unsupported shapes/masks/modes fail, rather than silently claiming compatibility.
"""
from dataclasses import dataclass
import math

@dataclass(frozen=True)
class Level:
    lod:int
    width:int
    offset:int
    size:int

def layout(large,small,aspect=3,format=10,mask=3):
    if type(large) is not int or type(small) is not int or not 0<=large<=small<=8:
        raise ValueError('Invalid Glide 2 LOD interval')
    if aspect!=3 or format not in (10,11,12) or mask!=3:
        raise ValueError('Reference supports square RGB565/ARGB1555/ARGB4444 with BOTH only')
    offset=0;levels=[]
    for lod in range(large,small+1):
        width=256>>lod;size=width*width*2
        levels.append(Level(lod,width,offset,size));offset+=size
    return tuple(levels)

def split_host(data,levels):
    if not levels or len(data)!=levels[-1].offset+levels[-1].size:
        raise ValueError('Host payload length differs from the complete chain')
    # Owned copies: later reuse of the guest upload buffer cannot mutate levels.
    return tuple(bytes(data[level.offset:level.offset+level.size]) for level in levels)

def select(absolute_lod,bias,large,small,mode=1,blend=False):
    layout(large,small)
    if mode not in (0,1) or blend:
        raise ValueError('Dither/trilinear reference not established')
    if not math.isfinite(absolute_lod) or not math.isfinite(bias) or not -8<=bias<=7.75 or bias*4!=int(bias*4):
        raise ValueError('Finite LOD and already-quantized quarter-step bias required')
    if mode==0:return large
    return math.floor(max(large,min(small,absolute_lod+bias)))

def tile_region(x,y,width,relative_level,atlas=2048):
    # Candidate design: preserve a base allocation, manually upload its own
    # levels into explicit atlas mip planes; never filter/generate across tiles.
    if width not in (1,2,4,8,16,32,64,128,256) or x%width or y%width or x<0 or y<0 or x+width>atlas or y+width>atlas:
        raise ValueError('Invalid aligned atlas tile')
    if type(relative_level) is not int or not 0<=relative_level<=int(math.log2(width)):
        raise ValueError('Level outside this tile')
    return (relative_level,x>>relative_level,y>>relative_level,width>>relative_level)

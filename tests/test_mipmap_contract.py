import sys
from pathlib import Path
import unittest
sys.path.insert(0,str(Path(__file__).resolve().parents[1]/'scripts'))
from mipmap_contract import layout,split_host,select,tile_region

class MipmapContract(unittest.TestCase):
    def test_host_offsets_and_known_full_chain_size(self):
        levels=layout(0,8)
        self.assertEqual([v.width for v in levels],[256,128,64,32,16,8,4,2,1])
        self.assertEqual([v.offset for v in levels],[0,131072,163840,172032,174080,174592,174720,174752,174760])
        self.assertEqual(levels[-1].offset+levels[-1].size,174762)
        for large in range(9):
            for small in range(large,9):
                for fmt in (10,11,12):
                    chain=layout(large,small,format=fmt)
                    self.assertEqual(sum(v.size for v in chain),sum(2*(256>>lod)**2 for lod in range(large,small+1)))
                    # Distinct original data per level; no downsampling permitted.
                    source=bytearray().join(bytes([v.lod,255-v.lod])*(v.width*v.width) for v in chain)
                    pieces=split_host(source,chain);source[:]=bytes(len(source))
                    for v,piece in zip(chain,pieces):self.assertEqual(piece,bytes([v.lod,255-v.lod])*(v.width*v.width))
                    for bad in (b'',bytes(sum(v.size for v in chain)-1),bytes(sum(v.size for v in chain)+1)):
                        with self.assertRaises(ValueError):split_host(bad,chain)

    def test_failures_do_not_claim_unimplemented_subset(self):
        for lo,hi in [(-1,8),(0,9),(8,7),(0,1.0),(True,3)]:
            with self.assertRaises(ValueError):layout(lo,hi)
        for opts in ({'aspect':2},{'format':0},{'mask':1},{'mask':2},{'mask':0}):
            with self.assertRaises(ValueError):layout(0,8,**opts)

    def test_selection_truncation_bias_limits_and_transitions(self):
        for lo,hi in [(0,8),(2,5),(8,8)]:
            for bias in (-8,-.5,0,.25,.5,7.75):
                for raw in [-100,0,1.49,1.5,1.99,2,3.25,8,100]:
                    expected=min(hi,max(lo,int((raw+bias)//1)))
                    self.assertEqual(select(raw,bias,lo,hi),expected)
                    self.assertEqual(select(raw,bias,lo,hi,mode=0),lo)
            # On/Off/On does not modify the input descriptor or accumulate bias.
            before=layout(lo,hi)
            sequence=[select(3.75,.25,lo,hi,mode=m) for m in (1,0,1)]
            self.assertEqual(sequence,[min(hi,max(lo,4)),lo,min(hi,max(lo,4))])
            self.assertEqual(before,layout(lo,hi))
        self.assertEqual(select(1.75,0,0,8),1) # NEAREST truncates, not rounds.
        self.assertEqual(select(1.75,.5,0,8),2)
        for raw,bias in [(float('nan'),0),(0,float('inf')),(0,-8.25),(0,8),(0,.1)]:
            with self.assertRaises(ValueError):select(raw,bias,0,8)
        with self.assertRaises(ValueError):select(2,0,0,8,mode=2)
        with self.assertRaises(ValueError):select(2,0,0,8,blend=True)

    def test_isolated_atlas_mip_planes_and_tile_edges(self):
        # Unrelated neighboring materials retain disjoint regions in every
        # shared plane, including mixed base sizes and the final 1x1 levels.
        pairs=[((0,0,256),(256,0,256)),((0,0,256),(256,0,64)),((1792,1792,256),(2047,2047,1))]
        # The third pair overlaps at base and must be detected, not blessed.
        for index,(a,b) in enumerate(pairs):
            for relative in range(min(a[2],b[2]).bit_length()):
                _,x,y,w=tile_region(*a,relative);_,u,v,z=tile_region(*b,relative)
                overlap=x<u+z and u<x+w and y<v+z and v<y+w
                self.assertEqual(overlap,index==2)
                for wrap in (False,True):
                    for tap in (-10,-1,0,w-1,w,w+10):
                        local=tap%w if wrap else min(w-1,max(0,tap))
                        self.assertTrue(x<=x+local<x+w)
        for args in [(0,0,256,9),(1,0,64,0),(0,0,3,0),(2048,0,1,0)]:
            with self.assertRaises(ValueError):tile_region(*args)

if __name__=='__main__':unittest.main()

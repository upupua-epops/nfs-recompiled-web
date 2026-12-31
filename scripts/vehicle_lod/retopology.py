"""Surface reduction and reprojection from the Charger pilot."""
from collections import defaultdict
import numpy as np
import bpy
from mathutils.bvhtree import BVHTree
from mesh import decode
from fixed_view import norm
from atlas_mask import used_pixels

def components(faces, nv):
    parent = list(range(nv))
    def root(i):
        while parent[i] != i:
            parent[i] = parent[parent[i]]
            i = parent[i]
        return i
    for a,b,c in faces:
        parent[root(b)] = root(a)
        parent[root(c)] = root(a)
    found = defaultdict(list)
    for i, face in enumerate(faces):
        found[root(face[0])].append(i)
    return sorted((np.array(ids) for ids in found.values()), key=len, reverse=True)


def clean_mesh(points, faces):
    # Welding is a geometry operation. Each source triangle keeps its own UVs
    # and flag for later surface transfer.
    _, first, remap = np.unique(np.round(points, 5), axis=0, return_index=True, return_inverse=True)
    pos = points[first]
    triangles = remap[faces]
    valid = (np.diff(np.sort(triangles,axis=1),axis=1)>0).all(axis=1)
    valid &= np.linalg.norm(cross(pos[triangles]),axis=1)>1e-9
    return pos, triangles[valid], np.flatnonzero(valid)


def cross(triangle):
    return np.cross(triangle[:,1]-triangle[:,0], triangle[:,2]-triangle[:,0])


def from_bvh(positions, triangles):
    return BVHTree.FromPolygons(positions.tolist(), triangles.tolist(), all_triangles=True)


def visible_components(positions, faces, groups):
    surface = from_bvh(positions, faces)
    rays = norm(np.asarray([(a,.39,b) for a,b in (
        (1,0),(-1,0),(0,1),(0,-1),(1,1),(1,-1),(-1,1),(-1,-1)
    )] + [(0,1,0),(1,-.16,0),(-1,-.16,0),(0,-.14,1),(0,-.14,-1)]))
    tris = positions[faces]
    facing = norm(cross(tris))
    centres = tris.mean(axis=1)
    areas = np.linalg.norm(cross(tris),axis=1)
    selected = []
    for j, ids in enumerate(groups):
        count = 0.0
        if j != 0:
            for i in ids[np.argsort(-areas[ids])[:64]]:
                for ray in rays:
                    if facing[i] @ ray < .03:
                        continue
                    hit,_,index,_ = surface.ray_cast((centres[i]+ray*8).tolist(),(-ray).tolist(),8.01)
                    if index == i:
                        count += areas[i]
                        break
        if j == 0 or count > .003:
            selected.append((ids, max(count, .005)))
    return selected


def decimate(points, faces, cap, pin=1000.0, ratio_scale=1., minimum_ratio=.67):
    if len(faces)<=cap:
        return points,faces
    compact, f = np.unique(faces,return_inverse=True)
    points = points[compact]
    faces = f.reshape(-1,3)
    mesh=bpy.data.meshes.new("source surface")
    mesh.from_pydata(points.tolist(),[],faces.tolist())
    mesh.validate()
    obj=bpy.data.objects.new("source surface",mesh)
    bpy.context.collection.objects.link(obj)
    modifier=obj.modifiers.new("Quadric geometry collapse","DECIMATE")
    modifier.ratio=ratio_scale*(cap-.1)/len(faces)
    modifier.use_collapse_triangulate=True
    # Keep extrema unless a vertex can contract towards the same extremum.
    group=obj.vertex_groups.new(name="extrema")
    extrema=np.unique(np.r_[points.argmin(axis=0),points.argmax(axis=0)])
    group.add(sorted(set(range(len(points)))-set(extrema)),1.0,"REPLACE")
    group.add(extrema.tolist(),0.0,"REPLACE")
    modifier.vertex_group=group.name
    modifier.vertex_group_factor=pin
    deps=bpy.context.evaluated_depsgraph_get()
    evaluated=obj.evaluated_get(deps)
    result=evaluated.to_mesh()
    result.calc_loop_triangles()
    out_p=np.array([v.co[:] for v in result.vertices],dtype=np.float32)
    out_f=np.array([t.vertices[:] for t in result.loop_triangles],dtype=np.uint32)
    evaluated.to_mesh_clear()
    bpy.data.objects.remove(obj,do_unlink=True)
    bpy.data.meshes.remove(mesh)
    if len(out_f) > cap and pin:
        return decimate(points, faces, cap, 0., minimum_ratio=minimum_ratio)
    if len(out_f) > cap and ratio_scale > minimum_ratio:
        return decimate(points, faces, cap, 0., ratio_scale*.81, minimum_ratio)
    if not len(out_f) or len(out_f)>cap:
        raise ValueError(f"Collapse missed cap {cap} with {len(out_f)} faces")
    return out_p,out_f


def body_geometry(source, budget, excluded):
    pos,_,words,_=decode(source)
    newpos,faces,ids=clean_mesh(pos,words[:,1:4])
    use=~excluded[ids]
    faces,ids=faces[use],ids[use]
    groups=visible_components(newpos,faces,components(faces,len(newpos)))
    non_shell = sum(score for _,score in groups[1:])
    remainder = round(budget*.20)
    caps=[max(4,min(len(g),round(remainder*score/max(non_shell,1e-9)))) for g,score in groups[1:]]
    positions, triangles, component_ids=[],[],[]
    for (group,_), cap in zip(groups,[budget-sum(caps)]+caps):
        selected=faces[group]
        if cap<4:
            continue
        v,f=decimate(newpos,selected,cap)
        triangles.append(f+sum(map(len,positions)))
        positions.append(v)
        component_ids.append(ids[group])
    return np.concatenate(positions),np.concatenate(triangles),component_ids


def simplify_component(points, faces, cap, reconstruct):
    if len(faces) <= cap:
        return points, faces
    if not reconstruct:
        _, unique = np.unique(np.sort(faces, axis=1), axis=0, return_index=True)
        return decimate(points, faces[np.sort(unique)], cap, minimum_ratio=.28)
    # Rebuild the component from spatial cells, preserving exact boundary
    # extrema. Per-component cells keep nearby disconnected panels apart.
    used, indices = np.unique(faces, return_inverse=True)
    local = points[used]
    indices = indices.reshape(-1, 3)
    span = float(np.ptp(local, axis=0).max())
    if span <= 1e-8:
        raise ValueError("component has no spatial extent")
    origin = local.min(axis=0)
    for divisions in (96, 64, 48, 32):
        cell = np.floor((local-origin)*divisions/span).astype(np.int32)
        _, remap = np.unique(cell, axis=0, return_inverse=True)
        clustered = np.zeros((remap.max()+1, 3), dtype=np.float32)
        np.add.at(clustered, remap, local)
        clustered /= np.bincount(remap)[:, None]
        for index in np.unique(np.r_[local.argmin(axis=0), local.argmax(axis=0)]):
            clustered[remap[index]] = local[index]
        tris = remap[indices]
        clustered, tris, _ = clean_mesh(clustered, tris)
        _, keep = np.unique(np.sort(tris, axis=1), axis=0, return_index=True)
        tris = tris[np.sort(keep)]
        if len(tris) < 4:
            break
        try:
            return decimate(clustered, tris, cap, minimum_ratio=.28)
        except ValueError:
            continue
    raise ValueError(f"unable to reconstruct component within {cap} faces")


def component_body(source, cap, excluded, reconstruct=False):
    points, _, words, _ = decode(source)
    points, faces, source_ids = clean_mesh(points, words[:,1:4])
    faces = faces[~excluded[source_ids]]
    groups = visible_components(points, faces, components(faces, len(points)))
    if not groups:
        raise ValueError("body has no visible component")
    # Weight by visible surface and keep all visible panels. A small
    # component needs enough faces to survive the independent collapse.
    minimum = [min(6, len(ids)) for ids, _ in groups]
    reserve = sum(minimum)
    if reserve > cap:
        raise ValueError(f"visible components require at least {reserve} faces")
    area = np.linalg.norm(cross(points[faces]), axis=1)
    weights = [max(1e-9, area[ids].sum())**.75 for ids, _ in groups]
    budgets = [min(len(g[0]), floor + int((cap-reserve)*weight/sum(weights)))
               for g, floor, weight in zip(groups, minimum, weights)]
    # Return the unused budget of already-small pieces to the largest shell.
    budgets[0] = min(len(groups[0][0]), budgets[0] + cap - sum(budgets))
    vertices, triangles = [], []
    offset = 0
    for (ids, _), budget in zip(groups, budgets):
        pos, tris = simplify_component(points, faces[ids], budget, reconstruct)
        vertices.append(pos)
        triangles.append(tris+offset)
        offset += len(pos)
    return np.concatenate(vertices), np.concatenate(triangles)


def barycentric(points, triangle):
    a=triangle[0]
    d=triangle[1:]-a
    u,v=((np.asarray(points)-a) @ np.linalg.pinv(d)).T
    return np.stack((1-u-v,u,v),axis=-1)


class SourceSurface:
    def __init__(self, source):
        self.pos,self.normal,self.words,self.uv=decode(source)
        self.faces=self.words[:,1:4]
        self.tris=self.pos[self.faces]
        self.geon=norm(cross(self.tris))
        self.tree=from_bvh(self.pos,self.faces)

    def hit(self, point, n, radius=.09):
        candidates=self.tree.find_nearest_range(point.tolist(),radius)
        if not candidates:
            candidates=[self.tree.find_nearest(point.tolist())]
        points=np.array([c[0][:] for c in candidates])
        ids=np.array([c[2] for c in candidates])
        ds=np.array([c[3] for c in candidates])
        turn=1-np.clip(self.geon[ids] @ n,-1.,1.)
        # Orientation penalty keeps projections on the visible sheet in
        # thin geometry such as windscreen and exterior trim.
        best=int(np.argmin(ds+.035*turn))
        return points[best], int(ids[best])

    def texture(self, points, n):
        midpoint=points.mean(axis=0)
        where,i=self.hit(midpoint,n)
        # Reproject into the source plane of the selected patch. Prefer
        # the source charts contiguous with that patch at corners.
        weights=barycentric(points,self.tris[i])
        tex=weights @ self.uv[i]
        return tex, self.words[i,4:8]

    def normal_at(self, point, n):
        where,i=self.hit(point,n)
        weights=barycentric([where],self.tris[i])[0]
        return norm(weights @ self.normal[self.faces[i]])


def area_normals(pos,faces):
    triangles=pos[faces]
    normals=np.zeros_like(pos)
    values=cross(triangles)
    for j in range(3):
        np.add.at(normals,faces[:,j],values)
    return norm(normals)


def wheel_geometry(source, segments):
    pos,n,orig,uv=decode(source)
    # The existing wheel uses the X axis. Build sections from the original
    # local axis bounds; the VIV pivot is kept in the FCE slot.
    x0,x1=pos[:,0].min(),pos[:,0].max()
    radius=np.linalg.norm(pos[:,1:],axis=1).max()
    theta=np.arange(segments)*2*np.pi/segments
    section=np.stack((np.cos(theta),np.sin(theta)),axis=-1)*radius
    v=np.concatenate([np.column_stack((np.full(segments,x),section)) for x in (x0,x1)])
    faces=[]
    for j in range(1,segments-1):
        faces.extend(((0,j+1,j),(segments,segments+j,segments+j+1)))
    for j in range(segments):
        k=(j+1)%segments
        faces.extend(((j,k,segments+k),(j,segments+k,segments+j)))
    return v,np.array(faces)


# Probe a regular set of interior points on each target triangle. UV fits
# are compared with oriented projections into the original texture.
WEIGHTS = np.asarray([[i/8,j/8,1-(i+j)/8] for i in range(9) for j in range(9-i)
                      if max(i,j,8-i-j)<8])
WEIGHTS = np.concatenate((WEIGHTS, np.eye(3)*.90+.10/3))
PSEUDOINVERSE = np.linalg.pinv(WEIGHTS)


class Atlas:
    def __init__(self, raw, high):
        self.header=raw[:18]
        width,height=struct.unpack_from("<HH",raw,12)
        if width!=256 or height!=256 or raw[0]!=0 or raw[17]&0x30:
            raise ValueError("Expected canonical a045 256² TGA")
        self.original=np.frombuffer(raw[18:],dtype=np.uint8,count=width*height*4).reshape(height,width,4)[::-1]
        self.footer=raw[18+width*height*4:]
        self.pixels=self.original.copy()
        self.occupied=used_pixels(high,width)
        self.before=self.occupied.copy()
        self.patches=[]

    def sample(self,uv):
        xy=np.clip(np.floor(np.asarray(uv)*256).astype(int),0,255)
        return self.original[xy[...,1],xy[...,0]].astype(float)

    def patch(self, width, height, sample):
        # Choose a rectangle from the interior of unused source atlas space.
        # Include a border texel on all sides for filtering.
        view=np.lib.stride_tricks.sliding_window_view(self.occupied,(height+2,width+2))
        places=np.argwhere(~np.any(view,axis=(2,3)))
        if not len(places):
            return None
        # Prefer a position next to already-used texels to limit fragmentation.
        y,x=map(int,places[0])
        y+=1
        x+=1
        data=sample(width,height)
        self.pixels[y-1:y+height+1,x-1:x+width+1]=np.pad(data,((1,1),(1,1),(0,0)),mode="edge")
        self.occupied[y-1:y+height+1,x-1:x+width+1]=True
        self.patches.append((x,y,width,height))
        return np.array([x+.5,y+.5]),np.array([width-1,height-1])

    def bytes(self):
        if not np.array_equal(self.pixels[self.before],self.original[self.before]):
            raise ValueError("Modified source atlas texels")
        return self.header+self.pixels[::-1].tobytes()+self.footer


def direct_uv(surface, triangle, n, atlas):
    points=WEIGHTS @ triangle
    hits=[surface.hit(point,n) for point in points]
    sampled=np.array([i for _,i in hits])
    desired=np.array([barycentric([p],surface.tris[i])[0] @ surface.uv[i] for p,i in hits])
    target=atlas.sample(desired)
    # Choose a surface flag by sampling the actual projected area, rather
    # than leaking the surface behind a window into the exterior.
    flags, frequency=np.unique(surface.words[sampled,7],return_counts=True)
    flag=flags[np.argmax(frequency)]
    suitable=sampled[surface.words[sampled,7]==flag]
    candidates=[]
    for i in sorted(set(suitable)):
        affine=barycentric(triangle,surface.tris[i]) @ surface.uv[i]
        if np.any(affine<-.015) or np.any(affine>1.015):
            continue
        mode=atlas.sample(WEIGHTS @ affine)
        discrepancy=np.mean(np.abs(mode[:,:3]-target[:,:3]))
        discrepancy+=.15*np.mean(np.abs(mode[:,3]-target[:,3]))
        discrepancy+=max(0.,np.linalg.norm(affine.max(0)-affine.min(0))-.45)*55.
        candidates.append((discrepancy, i, affine))
    affine=PSEUDOINVERSE @ desired
    if np.all((affine>=-.015)&(affine<=1.015)):
        mode=atlas.sample(WEIGHTS @ affine)
        candidates.append((np.mean(np.abs(mode[:,:3]-target[:,:3]))+.15*np.mean(np.abs(mode[:,3]-target[:,3])),int(suitable[0]),affine))
    # The best representative solid texel is also a safe option for narrow
    # trim and very small faces. This avoids extrapolating across islands.
    colour=np.mean(np.abs(target[:,None,:]-target[None,:,:]),axis=(0,2))
    solid=int(np.argmin(colour))
    candidates.append((float(colour[solid])+8.,int(suitable[0]),np.tile(desired[solid],(3,1))))
    error,index,uv=min(candidates,key=lambda value:value[0])
    return uv, surface.words[index,4:8]


def side_projections(source, atlas):
    surface=SourceSurface(source)
    lo=surface.pos.min(0)
    hi=surface.pos.max(0)
    # The side patch keeps the door livery legible at the Low distance.
    # Project the original outside of the corresponding car side.
    charts={}
    for sign in (-1,1):
        n=np.array([float(sign),0.,0.])
        x=lo[0] if sign<0 else hi[0]
        def artwork(width,height):
            sampling=[]
            for y in np.linspace(lo[1],hi[1],height):
                for z in np.linspace(lo[2],hi[2],width):
                    start=(x+sign*.1,y,z)
                    q,no,i,_=surface.tree.ray_cast(start,(-n).tolist(),1.24)
                    if q is None:
                        q,i=surface.hit(np.array([x,y,z]),n,radius=.36)
                    sampling.append(barycentric([q],surface.tris[i])[0] @ surface.uv[i])
            return atlas.sample(sampling).astype(np.uint8).reshape(height,width,4)
        tile=None
        for width,height in ((27,9),(25,8),(22,7)):
            tile=atlas.patch(width,height,artwork)
            if tile is not None:
                break
        if tile is None:
            raise ValueError("No free atlas strip for the Low side")
        charts[sign]=(tile, lo, hi)
    return charts


def transfer_body(source, position, faces, atlas, charts):
    triangles=position[faces]
    surface=SourceSurface(source)
    geo=norm(cross(triangles))
    out_pos=triangles.reshape(-1,3)
    smooth=area_normals(position,faces)
    normals=[]
    words=np.zeros((len(faces),14),dtype="<u4")
    words[:,1:4]=np.arange(len(faces)*3).reshape(-1,3)
    for i,(triangle,face,n) in enumerate(zip(triangles,faces,geo)):
        tex,flags=direct_uv(surface,triangle,n,atlas)
        if charts and abs(n[0]) > .78 and abs(triangle.mean(0)[0] - surface.pos.mean(0)[0]) > .32*np.ptp(surface.pos[:,0]):
            (origin,span),lo,hi=charts[1 if n[0]>0 else -1]
            xy=(triangle[:,[2,1]]-lo[[2,1]])/(hi-lo)[[2,1]]
            tex=(origin+np.clip(xy,0.,1.)*span)/atlas.edge
        words[i,4:8]=flags
        words[i,8:]=tex.T.astype("<f4").ravel().view("<u4")
        normals.extend(surface.normal_at(pos,guess) for pos, guess in zip(triangle,smooth[face]))
    return out_pos,np.asarray(normals),words


def make_wheel_texture(source, atlas):
    surface=SourceSurface(source)
    radius=np.linalg.norm(surface.pos[:,1:],axis=1).max()
    sign=np.sign(source[1][0])
    n=np.array([sign,0.,0.])
    x=surface.pos[:,0]
    outer=x.max() if sign>0 else x.min()
    def disk(width,height):
        points=[]
        for j in range(height):
            for i in range(width):
                u=2*i/(width-1)-1.
                v=2*j/(height-1)-1.
                factor=.996/max(1.,np.hypot(u,v))
                p=(outer+sign*.5,v*radius*factor,u*radius*factor)
                q,no,idx,dist=surface.tree.ray_cast(p,(-n).tolist(),.9)
                if q is None:
                    q,idx=surface.hit(np.array((outer,v*radius*factor,u*radius*factor)),n)
                points.append(barycentric([q],surface.tris[idx])[0] @ surface.uv[idx])
        return atlas.sample(np.asarray(points)).astype(np.uint8).reshape(height,width,4)
    patch=atlas.patch(16,16,disk)
    if patch is None:
        raise ValueError("No room for an outboard wheel transfer")
    return patch


def transfer_wheel(source, segments, atlas, patch):
    positions,faces=wheel_geometry(source,segments)
    surface=SourceSurface(source)
    sign=np.sign(source[1][0])
    triangle=positions[faces]
    normals=[]
    words=np.zeros((len(faces),14),dtype="<u4")
    words[:,1:4]=np.arange(len(faces)*3).reshape(-1,3)
    radius=np.linalg.norm(positions[:,1:],axis=1).max()
    disk_origin,disk_span=patch
    n=norm(cross(triangle))
    for i,(v,direction) in enumerate(zip(triangle,n)):
        if abs(direction[0])>.95:
            if direction[0]*sign>0:
                tex=(disk_origin+disk_span*((v[:,[2,1]]/radius+.999999)*.5))/256.
            else:
                # Interior wheel face uses an actual dark tread texel.
                _,idx=surface.hit(np.array([0.,radius,0.]),np.array([0.,1.,0.]))
                tex=np.tile(surface.uv[idx].mean(0),(3,1))
            normals.extend([direction]*3)
        else:
            _,idx=surface.hit(v.mean(0),direction)
            tex=np.tile(surface.uv[idx].mean(0),(3,1))
            normals.extend(norm(np.column_stack((np.zeros(3),v[:,1:]))))
        words[i,4:8]=surface.words[0,4:8]
        words[i,8:]=tex.T.astype("<f4").ravel().view("<u4")
    return triangle.reshape(-1,3),np.asarray(normals),words


def compact_mesh(data):
    positions,normals,words=data
    labels=np.column_stack((positions.astype("<f4"),normals.astype("<f4")))
    _, first, remap=np.unique(labels,axis=0,return_index=True,return_inverse=True)
    words=words.copy()
    words[:,1:4]=remap[words[:,1:4]]
    return positions[first],normals[first],words



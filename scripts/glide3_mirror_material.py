#!/usr/bin/env python3
"""Offline mirror evidence/resource comparison; never starts a game or changes assets.

Only the captured shader's established one-level ARGB1555, LINEAR/REPEAT,
affine-color and perspective-UV path is modeled. A resource match is not a
measurement of Windows, nor a readback of the original GPU texture object.
SHPI/FRD layout reference: AndyGura/tailslab resources/NFS3.md (primary parser).
"""
import argparse
import base64
import hashlib
import json
import math
from pathlib import Path
import struct
import zlib


def refpack(data):
    """Strict short-header RefPack decoder, with overlapping backreferences."""
    if data[:2] != b'\x10\xfb' or len(data) < 5:
        raise ValueError('Expected the reviewed 10fb RefPack header')
    expected = int.from_bytes(data[2:5], 'big')
    out, pos = bytearray(), 5
    while pos < len(data):
        code = data[pos]; pos += 1
        extra = 1 if code < 0x80 else 2 if code < 0xc0 else 3 if code < 0xe0 else 0
        if pos + extra > len(data):
            raise ValueError('Truncated control')
        args = data[pos:pos+extra]; pos += extra
        if code < 0x80:
            literal, count, distance = code & 3, ((code >> 2) & 7)+3, ((code & 0x60) << 3)+args[0]+1
        elif code < 0xc0:
            literal, count, distance = args[0] >> 6, (code & 63)+4, ((args[0] & 63) << 8)+args[1]+1
        elif code < 0xe0:
            literal, count, distance = code & 3, ((code & 12) << 6)+args[2]+5, ((code & 16) << 12)+(args[0] << 8)+args[1]+1
        else:
            literal, count, distance = ((code & 31)*4+4 if code < 0xfc else code & 3), 0, 0
        if pos+literal > len(data) or len(out)+literal+count > expected:
            raise ValueError('RefPack bounds')
        out.extend(data[pos:pos+literal]); pos += literal
        if count and distance > len(out):
            raise ValueError('Invalid backreference')
        for _ in range(count):
            out.append(out[-distance])
        if code >= 0xfc:
            if pos != len(data) or len(out) != expected:
                raise ValueError('RefPack length/terminator mismatch')
            return bytes(out)
    raise ValueError('No RefPack terminator')


def shpi1555(data):
    if len(data) < 16:
        raise ValueError('Truncated SHPI')
    magic, length, count = struct.unpack_from('<4sII', data)
    if magic != b'SHPI' or length != len(data) or count > (len(data)-16)//8:
        raise ValueError('Invalid SHPI directory')
    result = []
    for index in range(count):
        name, offset = struct.unpack_from('<4sI', data, 16+index*8)
        if offset < 16+count*8 or offset+16 > len(data):
            raise ValueError('Invalid image offset')
        code, width, height = struct.unpack_from('<IHH', data, offset)
        if code & 255 != 0x7e:
            continue  # Explicitly outside this comparison, not decoded as another format.
        if not width or not height or offset+16+width*height*2 > len(data):
            raise ValueError('Invalid ARGB1555 image range')
        raw = data[offset+16:offset+16+width*height*2]
        pixels = [((p >> 10 & 31)/31, (p >> 5 & 31)/31, (p & 31)/31, p >> 15)
                  for p, in struct.iter_unpack('<H', raw)]
        result.append(dict(index=index, name=name.decode('ascii'), offset=offset,
                           width=width, height=height, raw=raw, pixels=pixels))
    return result


def png_rgb(data):
    """Read bounded noninterlaced RGB/RGBA8 evidence PNGs, checking CRCs."""
    if data[:8] != b'\x89PNG\r\n\x1a\n':
        raise ValueError('Expected PNG')
    pos, packed, header = 8, bytearray(), None
    while pos < len(data):
        if pos+12 > len(data):
            raise ValueError('Truncated PNG chunk')
        size, kind = struct.unpack_from('>I4s', data, pos)
        if pos+size+12 > len(data):
            raise ValueError('Truncated PNG payload')
        body = data[pos+8:pos+8+size]
        if zlib.crc32(kind+body) != struct.unpack_from('>I', data, pos+8+size)[0]:
            raise ValueError('PNG CRC')
        if kind == b'IHDR':
            header = struct.unpack('>IIBBBBB', body)
        elif kind == b'IDAT':
            packed.extend(body)
        elif kind == b'IEND':
            break
        pos += size+12
    if header is None:
        raise ValueError('No PNG header')
    width, height, bits, color, compression, filtering, interlace = header
    if not 0 < width*height <= 4_000_000 or bits != 8 or color not in (2, 6) or any((compression, filtering, interlace)):
        raise ValueError('Unsupported evidence PNG')
    channels = 3 if color == 2 else 4
    stride = width*channels
    decoder = zlib.decompressobj()
    raw = decoder.decompress(packed, (stride+1)*height+1)
    if not decoder.eof or decoder.unused_data or len(raw) != (stride+1)*height:
        raise ValueError('PNG decoded length')
    pixels, previous = [], bytearray(stride)
    for y in range(height):
        row = bytearray(raw[(stride+1)*y+1:(stride+1)*(y+1)])
        mode = raw[(stride+1)*y]
        if mode > 4:
            raise ValueError('Invalid PNG filter')
        for i in range(stride):
            a, b, c = row[i-channels] if i >= channels else 0, previous[i], previous[i-channels] if i >= channels else 0
            p = a+b-c
            paeth = min(((abs(p-a), 0, a), (abs(p-b), 1, b), (abs(p-c), 2, c)))[2]
            row[i] = (row[i]+(0, a, b, (a+b)//2, paeth)[mode]) & 255
        pixels.extend(tuple(row[i:i+3]) for i in range(0, stride, channels))
        previous = row
    return width, height, pixels


def barycentric(vertices, x, y):
    a, b, c = vertices
    determinant = (b[1]-c[1])*(a[0]-c[0])+(c[0]-b[0])*(a[1]-c[1])
    if abs(determinant) < 1e-12:
        raise ValueError('Degenerate captured triangle')
    first = ((b[1]-c[1])*(x-c[0])+(c[0]-b[0])*(y-c[1]))/determinant
    second = ((c[1]-a[1])*(x-c[0])+(a[0]-c[0])*(y-c[1]))/determinant
    return first, second, 1-first-second


def coordinates(vertices, weights):
    q = sum(w*v[3] for w, v in zip(weights, vertices))
    if q <= 0 or not math.isfinite(q):
        raise ValueError('Invalid Q')
    uv = [sum(w*v[i] for w, v in zip(weights, vertices))/(256*q) for i in (8, 9)]
    color = [sum(w*v[i] for w, v in zip(weights, vertices)) for i in range(4, 8)]
    return q, uv, color


def sample(texture, uv):
    width, height = texture['width'], texture['height']
    x, y = uv[0]*width-.5, uv[1]*height-.5
    left, top = math.floor(x), math.floor(y)
    sx, sy = x-left, y-top
    return [sum(weight*texture['pixels'][(j % height)*width+(i % width)][channel]
                for i, j, weight in ((left, top, (1-sx)*(1-sy)), (left+1, top, sx*(1-sy)),
                                     (left, top+1, (1-sx)*sy), (left+1, top+1, sx*sy)))
            for channel in range(4)]


def fog_factor(q, table):
    if len(table) != 64 or any(not isinstance(x, int) or not 0 <= x <= 255 for x in table):
        raise ValueError('Expected complete 64-byte fog table')
    if q <= 0:
        return table[-1]/255
    mantissa, exponent = math.frexp(q)
    position = max(0., min(63., 4*(2-exponent-2*mantissa)))
    lo = math.floor(position); hi = min(63, lo+1)
    return (table[lo]*(1-position+lo)+table[hi]*(position-lo))/255


def predict(event, texture, table, x, y):
    weights = barycentric(event['vertices'], x+.5, y+.5)
    q, uv, color = coordinates(event['vertices'], weights)
    texel = sample(texture, uv)
    fog = fog_factor(q, table) if event['uniforms']['fogEnabled'] else 0.
    rgb = [255*(texel[i]*color[i]*(1-fog)+event['uniforms']['fogColor'][i]*fog) for i in range(3)]
    return dict(rgb=rgb, alpha=color[3]*texel[3], uv=uv, q=q, fog=fog, weights=weights,
                sampledTexture=texel, iteratedColor=color,
                windowDepth=sum(w*v[2] for w, v in zip(weights, event['vertices'])))


def analyze(capture, fsh, table):
    if not capture.get('complete') or capture.get('target') != 'mirror':
        raise ValueError('Expected complete mirror capture')
    # Select from measured state, not an assumed THRASH function or TMU address.
    events = [e for e in capture['events'] if e['kind'] == 'draw' and e.get('source') and e.get('samples')]
    if len(events) != 2 or len({(e['native'], e['nativeCall'], e['source']) for e in events}) != 1:
        raise ValueError('This comparator requires two retained triangles of one textured fan')
    for e in events:
        if e['uniforms']['combine'] != [1, 1] or e['texture']['parameters'] != dict(min=9729, mag=9729, wrapS=10497, wrapT=10497, baseLevel=0, maxLevel=0):
            raise ValueError('Unmodeled texture/combiner contract')
        if any(v[7] != 1 for v in e['vertices']):
            raise ValueError('Unmodeled nonopaque vertex')
    points = [(e, capture['selection']['points'][int(i)], s['sourceRGBA8'][:3])
              for e in events for i, s in e['samples'].items()]
    scores = []
    for texture in shpi1555(fsh):
        predictions = [predict(e, texture, table, p['x'], p['y']) for e, p, actual in points]
        error = sum((a-b)**2 for prediction, (_, _, actual) in zip(predictions, points)
                    for a, b in zip(prediction['rgb'], actual))/(3*len(points))
        scores.append((error, texture, predictions))
    scores.sort(key=lambda row: row[0])
    score, texture, predictions = scores[0]
    width, height, image = png_rgb(base64.b64decode(capture['images']['frame']['png'].split(',', 1)[1], validate=True))
    if (width, height) != (capture['width'], capture['height']):
        raise ValueError('Frame size mismatch')
    errors, worst, channels = [], [], []
    # All integer pixel centers strictly inside these triangles. No outlier removal.
    seen = set()
    for e in events:
        for y in range(max(0, math.floor(min(v[1] for v in e['vertices']))), min(height, math.ceil(max(v[1] for v in e['vertices'])))):
            for x in range(max(0, math.floor(min(v[0] for v in e['vertices']))), min(width, math.ceil(max(v[0] for v in e['vertices'])))):
                if min(barycentric(e['vertices'], x+.5, y+.5)) <= 1e-7 or (x, y) in seen:
                    continue
                seen.add((x, y)); prediction = predict(e, texture, table, x, y)
                actual = image[y*width+x]
                delta = [abs(a-b) for a, b in zip(actual, prediction['rgb'])]
                errors.append(max(delta)); channels.extend(delta)
                worst.append(dict(x=x, y=y, actual=actual, predicted=prediction['rgb'], maxChannelError=max(delta)))
    return dict(candidate={key: value for key, value in texture.items() if key not in ('pixels', 'raw')},
                opaqueTexels=sum(p[3] == 1 for p in texture['pixels']), totalTexels=len(texture['pixels']),
                pixelSHA256=hashlib.sha256(texture['raw']).hexdigest(), samples=[dict(point=p, actual=a, **v)
                for v, (_, p, a) in zip(predictions, points)], ranking=[dict(name=t['name'], mse=s) for s, t, _ in scores[:5]],
                region=dict(pixels=len(errors), withinOne=sum(e <= 1 for e in errors), withinTwo=sum(e <= 2 for e in errors),
                            maxChannelError=max(errors), meanAbsoluteChannelError=sum(channels)/len(channels),
                            worst=sorted(worst, key=lambda p: p['maxChannelError'], reverse=True)[:8]),
                caveats=['Resource identity is correlated from captured pixels, not a GPU texture readback.',
                         'Full fog bytes are supplied separately; the capture retains only their logged hash and first uniform.',
                         'Other draws may cover interior pixels; every comparison and outlier is retained in the summary.',
                         'No Windows pixels or complete native material-selection trace are inferred.'])


def correlate_frd(path, resource, events):
    """Match actual resource references and unchanged UV/color endpoints.

    A match identifies a native-resource candidate; it does not claim that the
    capture records a guest polygon ID or all clipping-generated vertices.
    """
    from frd_geometry import read_frd
    data = path.read_bytes(); geometry = read_frd(path)
    descriptors = {}
    for index in range(geometry['textureCount']):
        offset = geometry['textureStart']+4+index*47
        if struct.unpack_from('<H', data, offset+45)[0] == resource:
            descriptors[index] = struct.unpack_from('<8f', data, offset+8)
    counts, candidates = {}, []
    for block in geometry['blocks']:
        # position, bounds, six counts, vertices, then one ARGB32 per vertex.
        colors = block['offset']+84+len(block['vertices'])*12
        for group, polygons in enumerate(block['terrain']):
            for polygon in polygons:
                if polygon['texture'] not in descriptors:
                    continue
                key = str(group); counts[key] = counts.get(key, 0)+1
                corners = descriptors[polygon['texture']]
                matches = []
                seen = set()
                for event in events:
                    for v in event['vertices']:
                        uv = [v[8]/(256*v[3]), v[9]/(256*v[3])]
                        rgb = tuple(round(channel*255) for channel in v[4:7])
                        for corner, index in enumerate(polygon['indices']):
                            argb, = struct.unpack_from('<I', data, colors+4*index)
                            original = (argb >> 16 & 255, argb >> 8 & 255, argb & 255)
                            if rgb == original and max(abs(uv[i]-corners[2*corner+i]) for i in range(2)) < 1e-5 and corner not in seen:
                                seen.add(corner)
                                matches.append(dict(corner=corner, vertex=index, uv=uv, rgb=rgb, world=block['vertices'][index]))
                if len(matches) >= 2:
                    candidates.append(dict(block=block['index'], group=group, polygonOffset=polygon['offset'],
                                           descriptor=polygon['texture'], indices=polygon['indices'], endpoints=matches))
    return dict(descriptors={index: list(corners) for index, corners in descriptors.items()},
                terrainReferencesByGroup=counts, endpointCandidates=candidates,
                scope='Static UV/color association, not a runtime polygon-address trace')


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('log', type=Path); parser.add_argument('--qfs', type=Path, required=True)
    parser.add_argument('--fog-reference', type=Path, required=True); parser.add_argument('--fog-hash', default='24793d71')
    parser.add_argument('--frd', type=Path)
    parser.add_argument('--output', type=Path, required=True)
    args = parser.parse_args()
    root = Path(__file__).resolve().parents[1]
    if not any(args.output.resolve().is_relative_to(root/name) for name in ('local', 'build')):
        parser.error('Evidence output must stay inside ignored local/ or build/')
    log = args.log.read_text()
    captures = [json.loads(line.split('[frame-capture-evidence] ', 1)[1]) for line in log.splitlines() if '[frame-capture-evidence] ' in line]
    if len(captures) != 1:
        raise ValueError('Expected one capture')
    table = json.loads(args.fog_reference.read_text())['tables'][args.fog_hash]
    fnv = 2166136261
    for byte in table:
        fnv = ((fnv ^ byte)*16777619) & 0xffffffff
    if f'{fnv:08x}' != args.fog_hash or f'hash=0x{args.fog_hash}' not in log:
        raise ValueError('Complete reference table does not match logged hash')
    qfs = args.qfs.read_bytes(); fsh = refpack(qfs)
    result = analyze(captures[0], fsh, table)
    if args.frd:
        events = [e for e in captures[0]['events'] if e['kind'] == 'draw' and e.get('source') and e.get('samples')]
        result['frd'] = correlate_frd(args.frd, result['candidate']['index'], events)
    result['inputs'] = {str(path): hashlib.sha256(path.read_bytes()).hexdigest() for path in (args.log, args.qfs, args.fog_reference, args.frd) if path}
    result['decodedFSHSHA256'] = hashlib.sha256(fsh).hexdigest()
    args.output.parent.mkdir(parents=True, exist_ok=True)
    args.output.write_text(json.dumps(result, indent=2)+'\n')
    print(json.dumps({key: result[key] for key in ('candidate', 'ranking', 'region')}, indent=2))


if __name__ == '__main__':
    main()

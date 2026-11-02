#!/usr/bin/env python3
"""Read-only analysis of clock summaries and bounded raster witnesses, never game main."""
import argparse
import hashlib
import json
import math
from pathlib import Path
import re


def parse_witness(line):
    if '[race-raster-witness] ' not in line:return None
    prefix,separator,body=line.partition('vertices=')
    # Existing logs put filter/clamp after the vertices= marker but before
    # the first vertex. Retain them without parsing vertex components as state.
    metadata=prefix+(' '+body.split('[',1)[0] if separator else '')
    fields=dict(re.findall(r'\b([A-Za-z][A-Za-z0-9]*)=([^\s\[\]]+)',metadata))
    required=['n','native','role','ticks','presentation','source','format','textureAlpha','bounds','clip','target','depth','write','scale','cull','rejected','combine','alphaTest','ref','blend','fog']
    if not all(key in fields for key in required):raise ValueError('Incomplete raster witness')
    vertices=[]
    pattern=r'\[([^\[\]]+)\]'
    for body in re.findall(pattern,line):
        if ',z=' not in body:continue
        match=re.fullmatch(r'([^,]+),([^,]+),z=([^,]+),q=([^,]+),rgba=([^,]+),([^,]+),([^,]+),([^,]+),st=([^,]+),([^,]+),mappedZ=([^,]+)',body)
        if not match:raise ValueError('Invalid vertex witness')
        numbers=list(map(float,match.groups()))
        if not all(math.isfinite(n) for n in numbers):raise ValueError('Nonfinite vertex witness')
        vertices.append(numbers)
    if len(vertices)!=3:raise ValueError('Expected three recorded triangle vertices')
    return {'fields':fields,'vertices':vertices}


def analyze(text):
    clocks=[];witnesses=[];errors=[];backend=[];fresh=False
    for line in text.splitlines():
        if '[race-clock] ' in line or '[race-clock-final] ' in line:
            value=json.JSONDecoder().raw_decode(line.split('] ',1)[1])[0]
            if 'total' in value:clocks.append(value)
            if '[race-clock-final] ' in line:fresh=line.endswith('fresh=true')
        witness=parse_witness(line)
        if witness:witnesses.append(witness)
        if '[glide3-summary] ' in line:
            entry=json.JSONDecoder().raw_decode(line.split('[glide3-summary] ',1)[1])[0]
            # Strict exclusion of mixed transition/menu/configuration windows.
            # These are API/window rates, not unique compositor FPS or GPU time.
            if entry.get('entireWindowSameActiveConfiguration') and entry.get('windowMs',0)>0:
                seconds=entry['windowMs']/1000;c=entry['counters']
                backend.append(dict(configuration=entry['raceConfiguration'],session=entry['raceSession'],seconds=seconds,
                    presentationRequestsPerSecond=c['presents']/seconds,triangles=c['triangles'],glCalls=c['glRequests'],
                    glDraws=c['glDraw'],vertexBytes=c['vertexBytes'],batchFlushes=c['batchFlushes'],
                    glCallsPerRequestedTriangle=c['glRequests']/c['triangles'] if c['triangles'] else None,
                    nestedWallTimes=entry['cpuWallMs'],timingSchema=entry.get('timingSchema',1),
                    drawTimingPolicy=entry.get('drawTimingPolicy','Legacy complete Draw timing; total/max are inclusive elapsed'),
                    drawSamplingConfigured=entry.get('drawSamplingConfigured'),
                    timingCollection=entry.get('timingCollection'),
                    dispatchTimingPolicy=entry.get('dispatchTimingPolicy','Legacy complete Dispatch timing; total/max are inclusive elapsed'),
                    note='Elapsed times overlap; no CPU-only or GPU time attribution; schema2+ Dispatch and schema4 Draw durations are raw measured subsets, never legacy complete totals'))
        if any(tag in line for tag in ['[preview-abort]','[browser-error]','Assertion failed:','[glide3-missing]']):errors.append(line)
    if not clocks:raise ValueError('No identified race clock summaries')
    final=clocks[-1];world=final['total'];hud=final['displayedHUDTotal']
    world_delta=world['simulationSeconds']-world['validRealSeconds']
    hud_delta=hud['simulationSeconds']-hud['validRealSeconds']
    for totals in [world,hud]:
        if not all(math.isfinite(totals[key]) for key in ['validRealSeconds','simulationSeconds','simulationPerReal']) or totals['validRealSeconds']<=0:raise ValueError('Invalid valid-race timing sample')
        ratio=totals['simulationSeconds']/totals['validRealSeconds']
        if abs(ratio-totals['simulationPerReal'])>1e-8:raise ValueError('Inconsistent summary arithmetic')
    unique={}
    for clock in clocks:
        unique[(clock['session'],clock['ticks'],clock['total']['validRealSeconds'])]=clock
    windows=[c['window'] for c in unique.values() if c['window']['validRealSeconds']>=5]
    return {'final':final,'fresh':fresh,'worldErrorSeconds':world_delta,'hudErrorSeconds':hud_delta,
            'updatesPerValidSecond':world['worldUpdates']/world['validRealSeconds'],
            'uniqueWindows':windows,'witnesses':witnesses,'fatalMessages':errors,
            'currentConfiguration':final.get('graphics'),'configurationSequence':final.get('configurationSequence'),
            'currentConfigurationTotal':final.get('configurationTotal'),'singleConfigurationRaceBackendWindows':backend,
            'configurationWindows':[dict(configuration=c.get('configurationSequence'),graphics=c.get('graphics'),window=c['window']) for c in unique.values() if c.get('graphics') and c['window']['validRealSeconds']>=5],
            'limitations':['Counter rate is not physics trajectory/animation equivalence','Presentation requests are not verified visible frames','CPU witnesses are incomplete first-frame command samples, not GPU pixels']}


def sky_fixture(result):
    selected=[w for w in result['witnesses'] if w['fields']['combine']=='0/0' and w['fields']['fog']=='0']
    if not selected:raise ValueError('No untextured unfogged sky/mirror witnesses')
    lines=['// Generated from user log, NOT original resources. Keep this fixture ignored.',
           '// Input SHA256: '+result.get('input',{}).get('sha256','synthetic-test'),
           'struct RecordedSkyTriangle { unsigned id; std::array<driver_glide3::DriverVertex,3> vertices; int x,y; std::array<int,4> expected; std::array<uint32_t,4> clip; };',
           'inline const std::array<RecordedSkyTriangle,'+str(len(selected))+'> recordedSky{{']
    for w in selected:
        f=w['fields'];v=w['vertices']
        if (f['depth'],f['write'],f['cull'],f['blend'],f['alphaTest'],f['ref'])!=('1/7','0','0','1,5,4,0','4','0'):raise ValueError('Sky fixture contract differs; do not assume a state')
        x=round(sum(a[0] for a in v)/3);y=round(sum(a[1] for a in v)/3)
        a,b,c=v;px=x+.5;py=y+.5
        denominator=(b[1]-c[1])*(a[0]-c[0])+(c[0]-b[0])*(a[1]-c[1])
        wa=((b[1]-c[1])*(px-c[0])+(c[0]-b[0])*(py-c[1]))/denominator
        wb=((c[1]-a[1])*(px-c[0])+(a[0]-c[0])*(py-c[1]))/denominator
        weights=(wa,wb,1-wa-wb)
        if not all(0<=p<=1 for p in weights):raise ValueError('Fixture pixel outside triangle')
        expected=[round(sum(weights[j]*v[j][4+i] for j in range(3))*255) for i in range(4)]
        native=[]
        for p in v:
            rgba=[round(n*255) for n in p[4:8]];argb=(rgba[3]<<24)|(rgba[0]<<16)|(rgba[1]<<8)|rgba[2]
            # Undo the known native conversion only to replay through that DLL.
            values=[p[0],p[1],p[2]/65536,p[3]]
            def literal(value):
                text=format(value,'.10g')
                return text+('' if '.' in text or 'e' in text else '.0')+'f'
            fields=[literal(n) for n in values]
            fields += [hex(argb)+'u','0',literal(p[8]/(256*p[3])),literal(p[9]/(256*p[3]))]
            native.append('{'+','.join(fields)+'}')
        lines.append('{'+f['n']+',{{'+','.join(native)+'}},'+str(x)+','+str(y)+',{{'+','.join(map(str,expected))+'}},{{'+f['clip']+'}}},')
    lines += ['}};']
    return '\n'.join(lines)+'\n'


def main():
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('log',type=Path);p.add_argument('--output',type=Path,required=True);p.add_argument('--fixture',type=Path)
    a=p.parse_args();root=Path(__file__).resolve().parents[1]
    for destination in [a.output,a.fixture]:
        if destination and not any(destination.resolve().is_relative_to(root/base) for base in ['local','build']):p.error('Outputs must remain in ignored local/ or build/')
    data=a.log.read_bytes();result=analyze(data.decode());result['input']={'sha256':hashlib.sha256(data).hexdigest(),'bytes':len(data)}
    a.output.parent.mkdir(parents=True,exist_ok=True);a.output.write_text(json.dumps(result,indent=2)+'\n')
    if a.fixture:a.fixture.parent.mkdir(parents=True,exist_ok=True);a.fixture.write_text(sky_fixture(result))
    print(json.dumps({key:result[key] for key in ['fresh','worldErrorSeconds','hudErrorSeconds','updatesPerValidSecond']},indent=2))
    print('witnesses',len(result['witnesses']),'fatalMessages',len(result['fatalMessages']))

if __name__=='__main__':main()

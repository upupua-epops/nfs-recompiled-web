#!/usr/bin/env python3
"""Read bounded frame evidence as data; extract PNGs only to ignored directories."""
import argparse,base64,json
from pathlib import Path

def is_black(p):return p is not None and max(p[:3])<=3

def inspect(capture):
    selection=capture.get('selection') or {}
    result={'status':capture.get('status'),'complete':capture.get('complete',False) and bool(selection.get('points')) and capture.get('candidateStillMatches',capture.get('candidateStillBlack')) is not None,'traceRecorded':capture.get('traceRecorded',bool(capture.get('events'))),'selectionCriterion':selection.get('criterion','rgb-black'),'contextAttributes':capture.get('contextAttributes'),'unsupported':capture.get('unsupported',[]),'candidateStillBlack':capture.get('candidateStillBlack'),'candidateStillMatches':capture.get('candidateStillMatches'),'presentationDifferentRGBPixels':capture.get('presentationDifferentRGBPixels'),'presentationDifferentAlphaPixels':capture.get('presentationDifferentAlphaPixels'),'presentationExtentMismatch':capture.get('canvasSize')!=[capture.get('width'),capture.get('height')],'points':[]}
    for i,point in enumerate((capture.get('selection') or {}).get('points',[])):
        timeline=[];first_black=None;first_zero_alpha=None;received_color=False;covered=0
        for event in capture.get('events',[]):
            sample=event.get('samples',{}).get(str(i),event.get('samples',{}).get(i))
            if not sample:continue
            before,after=sample['before'],sample['after'];state=event['state'];tests=event.get('tests',{}).get(str(i),{})
            x=point['x']+.5;y=capture['height']-point['y']-.5;s=state['scissor']
            inside=not state['scissorEnabled'] or s[0]<=x<s[0]+s[2] and s[1]<=y<s[1]+s[3]
            observation='No RGB change'
            if event['kind']=='draw':
                if tests.get('pending'):observation='GPU query pending; no rejection classification'
                elif tests.get('rasterWithoutScissor') is False:observation='No GPU raster sample (clip/cull/raster edge); scissor ignored in probe'
                elif not inside:observation='Outside actual scissor'
                elif tests.get('alphaWithoutDepthOrScissor') is False:observation='Fragment discard; alpha test in recognized production shader'
                elif tests.get('alphaAndDepthWithoutScissor') is False:observation='Depth rejection after raster/fragment pass'
                elif state['colorMask'][:3]==[False,False,False]:observation='All RGB writes masked'
                elif tests.get('alphaAndDepthWithoutScissor') is True:covered+=1;observation='Raster, alpha and depth pass; inspect source/blend/color mask'
                else:observation='No completed per-point GPU probe'
            if before[:3]!=after[:3]:observation='RGB changed' if observation=='No RGB change' else observation+'; RGB changed'
            if not is_black(after):received_color=True
            if not is_black(before) and is_black(after) and first_black is None:first_black=event['index']
            if before[3]!=0 and after[3]==0 and first_zero_alpha is None:first_zero_alpha=event['index']
            if before[3]!=after[3]:observation+='; alpha changed'
            timeline.append({'event':event['index'],'kind':event['kind'],'native':event.get('native'),'nativeCall':event.get('nativeCall'),'before':before,'after':after,'sourceRGBA8':sample.get('sourceRGBA8'),'observation':observation})
        result['points'].append({'point':point,'firstBlackOverwriteEvent':first_black,'firstZeroAlphaWriteEvent':first_zero_alpha,'receivedNonblack':received_color,'passingDraws':covered,'timeline':timeline})
    result['limits']='Only complete retained traces with persistent candidates support exclusions; passing probes/unchanged RGB do not establish Windows fidelity or identify a missing original resource.'
    result['target']=capture.get('target','sky');result['mirrorObservedInRecordedFrame']=capture.get('mirrorObservedInRecordedFrame')
    result['candidateMatchMeaning']=capture.get('candidateMatchMeaning','RGB-black or zero-alpha predicate')
    return result

def main():
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('log',type=Path);p.add_argument('--output',type=Path,required=True);p.add_argument('--images',type=Path);a=p.parse_args()
    root=Path(__file__).resolve().parents[1]
    for dest in [a.output,a.images]:
        if dest and not any(dest.resolve().is_relative_to(root/name) for name in ['local','build']):p.error('Output must remain inside ignored local/ or build/')
    captures=[]
    for line in a.log.read_text().splitlines():
        if '[frame-capture-evidence] ' in line:captures.append(json.loads(line.split('[frame-capture-evidence] ',1)[1]))
    if not captures:raise ValueError('No frame-capture-evidence in log')
    reports=[inspect(c) for c in captures]
    a.output.parent.mkdir(parents=True,exist_ok=True);a.output.write_text(json.dumps(reports,indent=2)+'\n')
    if a.images:
        a.images.mkdir(parents=True,exist_ok=True)
        for i,c in enumerate(captures):
            for name,image in c.get('images',{}).items():
                if name not in ['seed','seedCanvas','frame','canvas']:raise ValueError('Unexpected image identifier')
                if not image or not image.get('png'):continue
                png=image['png'];assert png.startswith('data:image/png;base64,') and len(png)<=2097152
                data=base64.b64decode(png.split(',',1)[1],validate=True);assert data.startswith(b'\x89PNG\r\n\x1a\n')
                with (a.images/f'capture-{i+1}-{name}.png').open('xb') as out:out.write(data)
    for r in reports:print(json.dumps({key:r[key] for key in ['status','complete','traceRecorded','selectionCriterion','candidateStillBlack','candidateStillMatches','presentationDifferentRGBPixels','presentationDifferentAlphaPixels']},indent=2))

if __name__=='__main__':main()

#!/usr/bin/env python3
"""Run only the synthetic frame-capture GPU page in Safari, never the game."""
import argparse,base64,json,time
from pathlib import Path
from urllib.request import Request,urlopen

def main():
 p=argparse.ArgumentParser(description=__doc__);p.add_argument('--id',required=True);p.add_argument('--capture-screen',action='store_true',help='One compositor screenshot of the isolated alpha comparison, never the game');a=p.parse_args()
 if not a.id.startswith('nfs-glide3-frame-capture-') or not a.id.replace('-','').isalnum():p.error('Explicit isolated capture-test ID required')
 root=Path(__file__).resolve().parents[1];base='http://127.0.0.1:4444'
 def request(path,data=None,method=None):
  with urlopen(Request(base+path,data=json.dumps(data).encode() if data is not None else None,headers={'Content-Type':'application/json'},method=method or ('POST' if data is not None else 'GET')),timeout=30) as r:return json.load(r)['value']
 session=request('/session',{'capabilities':{'alwaysMatch':{'browserName':'safari'}}})['sessionId'];endpoint='/session/'+session
 try:
  request(endpoint+'/url',{'url':'http://127.0.0.1:8001/glide3-context-preview/'+a.id+'/index.html'})
  request(endpoint+'/execute/sync',{'script':"document.querySelector('#start').click();",'args':[]})
  for _ in range(100):
   value=request(endpoint+'/execute/sync',{'script':'return {id:window.captureProbeId,status:document.querySelector("#status").textContent,result:window.captureResult,alphaResult:window.alphaCaptureResult,mirrorResult:window.mirrorCaptureResult,compositionProof:window.compositionProof,devicePixelRatio:devicePixelRatio};','args':[]})
   if 'PASS' in value['status'] or 'FAIL' in value['status']:break
   time.sleep(.2)
  out=root/'local/glide3-feasibility'/ (a.id+'.json');out.write_text(json.dumps(value,indent=2)+'\n')
  print(value['status']);assert 'FRAME-CAPTURE-GPU-PASS' in value['status'] and value['id']==a.id
  if a.capture_screen:
   time.sleep(.2)
   (out.with_suffix('.png')).write_bytes(base64.b64decode(request(endpoint+'/screenshot')))
  if value.get('compositionProof'):print('composition',json.dumps(value['compositionProof']))
  print('events',len(value['result']['events']),'point probes',value['result']['probes'],'CPU readbacks',value['result']['cpuReadbacks'])
  if value.get('mirrorResult'):
   mirror=value['mirrorResult'];assert mirror['complete'] and mirror['mirrorObservedInRecordedFrame'];print('MIRROR-CAPTURE-GPU-PASS',len(mirror['events']),'events',mirror['probes'],'point probes',mirror['cpuReadbacks'],'readbacks')
 finally:request(endpoint,method='DELETE')
if __name__=='__main__':main()

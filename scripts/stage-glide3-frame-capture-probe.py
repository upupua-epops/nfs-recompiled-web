#!/usr/bin/env python3
"""Stage only the synthetic capture-instrumentation test; never game main."""
import argparse,json,hashlib
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1]
def fp(p):return {'size':p.stat().st_size,'sha256':hashlib.sha256(p.read_bytes()).hexdigest()}
def main():
 p=argparse.ArgumentParser(description=__doc__);p.add_argument('--id',required=True);a=p.parse_args()
 if not a.id.replace('-','').isalnum():p.error('Unsafe ID')
 server=ROOT/'build/web-modern-texture-clamp';info=json.loads((server/'build-info.json').read_text())
 before={n:fp(server/n) for n in info['artifacts']};assert before==info['artifacts']
 out=server/'glide3-context-preview'/a.id;out.mkdir(parents=True,exist_ok=False)
 template=ROOT/'experiments/modern-glide3/frame_capture_probe.html';library=ROOT/'experiments/modern-glide3/frame_capture.js'
 text=template.read_text().replace('/*CAPTURE_LIBRARY*/',library.read_text()).replace('<title>','<script>window.captureProbeId='+json.dumps(a.id)+'</script><title>',1)
 (out/'index.html').write_text(text)
 (out/'probe-info.json').write_text(json.dumps({'id':a.id,'scope':'Synthetic GPU instrumentation checks; no DLL/game execution','artifacts':{'index.html':fp(out/'index.html')},'sources':{str(f.relative_to(ROOT)):fp(f) for f in [template,library,Path(__file__)]}},indent=2)+'\n')
 assert before=={n:fp(server/n) for n in before}
 print('http://127.0.0.1:8001/'+str(out.relative_to(server))+'/index.html')
if __name__=='__main__':main()

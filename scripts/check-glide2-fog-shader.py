#!/usr/bin/env python3
"""Compare the actual Glide2 shader strings in Safari, never run a game.

The reference header is an explicit preserved pre-change glidefog.h. Only the
shader strings are extracted; this is not a test of SDL/THRASH integration.
All generated files are confined to a new ignored probe directory.
"""
import argparse
import json
from pathlib import Path
import re
import subprocess
from urllib.request import Request, urlopen

ROOT = Path(__file__).resolve().parents[1]

HTML = r'''<!doctype html><meta charset="utf-8"><title>Glide2 fog shader regression</title>
<button id="start">Run isolated shader test</button><canvas width="64" height="32"></canvas>
<pre id="result"></pre><script>
const shaders=SHADERS;
start.onclick=()=>{try{
 const gl=document.querySelector('canvas').getContext('webgl2',{alpha:false,antialias:false});
 if(!gl)throw Error('WebGL2 unavailable');
 const check=(ok,message)=>{if(!ok)throw Error(message);};
 const program=source=>{
  const p=gl.createProgram();
  for(const [type,text] of [[gl.VERTEX_SHADER,source.vertex],[gl.FRAGMENT_SHADER,source.fragment]]){
   const s=gl.createShader(type);gl.shaderSource(s,text);gl.compileShader(s);
   check(gl.getShaderParameter(s,gl.COMPILE_STATUS),gl.getShaderInfoLog(s));gl.attachShader(p,s);gl.deleteShader(s);
  }
  gl.linkProgram(p);check(gl.getProgramParameter(p,gl.LINK_STATUS),gl.getProgramInfoLog(p));return p;
 };
 const before=program(shaders.before),after=program(shaders.after);
 const texture=(width,height,pixels)=>{const t=gl.createTexture();gl.bindTexture(gl.TEXTURE_2D,t);
  gl.texImage2D(gl.TEXTURE_2D,0,gl.RGBA8,width,height,0,gl.RGBA,gl.UNSIGNED_BYTE,pixels);
  gl.texParameteri(gl.TEXTURE_2D,gl.TEXTURE_MIN_FILTER,gl.NEAREST);gl.texParameteri(gl.TEXTURE_2D,gl.TEXTURE_MAG_FILTER,gl.NEAREST);return t;};
 const target=texture(64,32,null),fbo=gl.createFramebuffer();gl.bindFramebuffer(gl.FRAMEBUFFER,fbo);
 gl.framebufferTexture2D(gl.FRAMEBUFFER,gl.COLOR_ATTACHMENT0,gl.TEXTURE_2D,target,0);
 check(gl.checkFramebufferStatus(gl.FRAMEBUFFER)===gl.FRAMEBUFFER_COMPLETE,'incomplete RGBA target');
 const white=texture(1,1,new Uint8Array([255,255,255,255]));
 const vertices=[];
 for(const [x,y] of [[-1,-1],[1,-1],[-1,1],[-1,1],[1,-1],[1,1]])
  vertices.push(x,y,0,.8,.2,.4,.5,0,0,1,1,0,x<0?.01:.0002,0,1,0,0);
 const vao=gl.createVertexArray();gl.bindVertexArray(vao);const buffer=gl.createBuffer();gl.bindBuffer(gl.ARRAY_BUFFER,buffer);
 gl.bufferData(gl.ARRAY_BUFFER,new Float32Array(vertices),gl.STATIC_DRAW);
 const draw=(p,table,mode,level)=>{
  gl.useProgram(p);let offset=0;
  for(const [name,size] of [['g_position',3],['g_color',4],['g_texCoord',2],['g_combine',4],['g_atlasInfo',4]]){
   const location=gl.getAttribLocation(p,name);check(location>=0,'missing '+name);
   gl.enableVertexAttribArray(location);gl.vertexAttribPointer(location,size,gl.FLOAT,false,68,offset*4);offset+=size;
  }
  const loc=name=>{const l=gl.getUniformLocation(p,name);check(l!==null,'missing '+name);return l;};
  gl.uniformMatrix4fv(loc('u_transform'),false,new Float32Array([1,0,0,0,0,1,0,0,0,0,1,0,0,0,0,1]));
  gl.uniform1i(loc('u_fogMode'),mode);gl.uniform1i(loc('u_fogLevel'),level);
  gl.uniform3f(loc('u_fogColor'),32/255,64/255,128/255);gl.uniform1fv(loc('u_fogTable[0]'),table);
  gl.activeTexture(gl.TEXTURE0);gl.bindTexture(gl.TEXTURE_2D,white);gl.uniform1i(loc('u_texture'),0);
  gl.viewport(0,0,64,32);gl.disable(gl.BLEND);gl.disable(gl.DITHER);gl.disable(gl.SCISSOR_TEST);
  gl.clearColor(0,0,0,0);gl.clear(gl.COLOR_BUFFER_BIT);gl.drawArrays(gl.TRIANGLES,0,6);
  const pixels=new Uint8Array(64*32*4);gl.readPixels(0,0,64,32,gl.RGBA,gl.UNSIGNED_BYTE,pixels);
  check(gl.getError()===gl.NO_ERROR,'GPU error');return pixels;
 };
 let comparisons=0;const samples=[];
 for(let pattern=0;pattern<5;pattern++){
  const table=Float32Array.from({length:64},(_,i)=>pattern<3?[0,128/255,1][pattern]:pattern===3?4*i/255:((i*37)%256)/255);
  for(const mode of [0,2]){
   for(let level=0;level<5;level++){
    const a=draw(before,table,mode,level),b=draw(after,table,mode,level);
    check(a.every((v,i)=>v===b[i]),`unchanged level ${level} mode ${mode} pattern ${pattern}`);comparisons++;
   }

  }
 }
 gl.deleteBuffer(buffer);gl.deleteVertexArray(vao);gl.deleteTexture(white);gl.deleteTexture(target);
 gl.deleteFramebuffer(fbo);gl.deleteProgram(before);gl.deleteProgram(after);
 window.probeResult={pass:true,comparisons,rgbaBytesPerComparison:64*32*4,samples,
  scope:'Actual Glide2 vertex/fragment shader strings, controlled GL state; not game or SDL/THRASH integration'};
}catch(e){window.probeResult={pass:false,error:String(e),stack:e.stack};}
 result.textContent=JSON.stringify(window.probeResult,null,2);
};</script>'''


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('--reference-header', type=Path, required=True)
    p.add_argument('--id', required=True)
    a = p.parse_args()
    if not re.fullmatch(r'[a-zA-Z0-9-]+', a.id):
        p.error('Unsafe identifier')
    reference = a.reference_header.resolve()
    if not any(reference.is_relative_to(ROOT / n) for n in ('local', 'build')):
        p.error('Use an explicit ignored pre-change reference header')
    out = ROOT / 'build/web-modern-texture-clamp/glide3-context-preview' / a.id
    out.mkdir(exist_ok=False)
    text = (ROOT / 'src/lib/gliderenderer.cpp').read_text()
    source = text[text.index('static const char g_glVertexShader'):text.index('struct GlVertex')]
    programs = {}
    for label, header in [('before', reference), ('after', ROOT / 'include/lib/glidefog.h')]:
        translation = ('#include <cstdio>\n#include ' + json.dumps(str(header)) +
                       '\n#include ' + json.dumps(str(ROOT / 'include/lib/glidetexture.h')) +
                       '\n#define NFS_SHADER_VERSION "#version 300 es\\nprecision highp float;\\nprecision highp int;\\n"\n' + source +
                       '\nint main(){fwrite(g_glVertexShader,1,sizeof(g_glVertexShader),stdout);'
                       'fwrite(g_glFragmentShader,1,sizeof(g_glFragmentShader),stdout);}\n')
        cpp, exe = out / (label + '.cpp'), out / (label + '-strings')
        cpp.write_text(translation)
        subprocess.run(['c++', '-std=c++17', str(cpp), '-o', str(exe)], check=True)
        vertex, fragment, end = subprocess.check_output([str(exe)]).decode().split('\0')
        assert not end
        programs[label] = dict(vertex=vertex, fragment=fragment)
    (out / 'index.html').write_text(HTML.replace('SHADERS', json.dumps(programs)))

    def request(path, body=None, method=None):
        r = Request('http://127.0.0.1:4444' + path,
                    data=json.dumps(body).encode() if body is not None else None,
                    headers={'Content-Type': 'application/json'}, method=method)
        with urlopen(r, timeout=40) as response:
            return json.load(response)['value']

    session = request('/session', {'capabilities': {'alwaysMatch': {'browserName': 'safari'}}})['sessionId']
    base = '/session/' + session
    try:
        request(base + '/url', {'url': 'http://127.0.0.1:8001/glide3-context-preview/' + a.id + '/index.html'})
        request(base + '/execute/sync', {'script': "document.querySelector('#start').click();", 'args': []})
        result = request(base + '/execute/sync', {'script': 'return window.probeResult;', 'args': []})
        (out / 'result.json').write_text(json.dumps(result, indent=2) + '\n')
        assert result['pass'], result
        print('GLIDE2-FOG-SHADERS-PASS:', json.dumps(result))
    finally:
        request(base, method='DELETE')


if __name__ == '__main__':
    main()

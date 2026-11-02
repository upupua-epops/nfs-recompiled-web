// Opt-in, one-publication-interval trace. No WebGL wrappers exist while idle.
(function(root){
'use strict';
const MAGIC=0x4e465343,MAX_EVENTS=128,MAX_PROBES=48;
function black(p,i){return p[i]<=3 && p[i+1]<=3 && p[i+2]<=3;}
function findBand(p,w,h,criterion='rgb-black'){
 const rows=[];let blackCount=0;
 for(let y=0;y<h;y++){
  let start=-1,best=[0,0];
  for(let x=0;x<=w;x++){
   const offset=(y*w+x)*4,yes=x<w && (criterion==='zero-alpha'?p[offset+3]===0:black(p,offset));if(yes)++blackCount;
   if(yes && start<0)start=x;
   if(!yes && start>=0){if(x-start>best[1]-best[0])best=[start,x];start=-1;}
  }
  rows.push(best);
 }
 const groups=[];let g=null;
 rows.forEach((r,y)=>{
  if(r[1]-r[0]<w*.35){g=null;return;}
  const overlap=g?Math.min(r[1],g.right)-Math.max(r[0],g.left):0;
  if(!g || overlap<.7*Math.min(r[1]-r[0],g.right-g.left)){g={top:y,bottom:y+1,left:r[0],right:r[1],rows:[]};groups.push(g);}
  g.bottom=y+1;g.rows.push([y,...r]);
 });
 const candidates=groups.filter(g=>g.bottom-g.top>=3 && g.bottom-g.top<=h*.5 && g.right-g.left>4*(g.bottom-g.top))
  .sort((a,b)=>(b.right-b.left)*(b.bottom-b.top)-(a.right-a.left)*(a.bottom-a.top));
 if(blackCount>w*h*.85 || !candidates.length){
  if(criterion==='rgb-black'){const alpha=findBand(p,w,h,'zero-alpha');if(alpha.points.length)return {...alpha,rawBlackFraction:blackCount/(w*h)};}
  return {points:[],candidates:[],criterion,matchingFraction:blackCount/(w*h),reason:'No bounded RGB-black or zero-alpha horizontal component; no coordinates invented'};
 }
 const best=candidates[0],row=best.rows[Math.floor(best.rows.length/2)];
 return {points:[.25,.5,.75].map(f=>({x:Math.floor(row[1]+(row[2]-row[1]-1)*f),y:row[0]})),
  candidates:candidates.slice(0,4).map(({top,bottom,left,right})=>({top,bottom,left,right})),criterion,matchingFraction:blackCount/(w*h),reason:'Longest '+criterion+' runs grouped across adjacent rows; candidate, not semantic sky identification or compositor prediction'};
}
function contains(v,x,y){
 const [a,b,c]=v,d=(b[1]-c[1])*(a[0]-c[0])+(c[0]-b[0])*(a[1]-c[1]);if(!d)return false;
 const u=((b[1]-c[1])*(x-c[0])+(c[0]-b[0])*(y-c[1]))/d;
 const t=((c[1]-a[1])*(x-c[0])+(a[0]-c[0])*(y-c[1]))/d;
 return u>=-1e-7 && t>=-1e-7 && u+t<=1+1e-7;
}
function fnv(bytes){let h=2166136261;for(const b of bytes)h=Math.imul(h^b,16777619);return (h>>>0).toString(16).padStart(8,'0');}
function mirrorRegion(box,width,height){
 const [x,y,w,h]=box,top=height-y-h;
 if(x<=0||x+w>=width||top<0||top+h>height/4||w<=2*h||w<width/8||h<8)return null;
 return {left:x,top,right:x+w,bottom:top+h};
}
function mirrorSelection(rect){return {criterion:'mirror-region',rect,points:[.25,.5,.75].map(f=>({x:Math.floor(rect.left+(rect.right-rect.left)*f),y:Math.floor(rect.top+(rect.bottom-rect.top)*.8)})),reason:'Lower region of an actual clipped local-color background in the top interior of the frame; candidate mirror, not a material or defect classification',origin:'recognized shader and actual GL scissor'};}
class Capture {
 constructor(gl,hooks={},target='sky'){if(!['sky','mirror'].includes(target))throw Error('Unknown capture target');this.target=target;this.gl=gl;this.hooks=hooks;this.raw={};this.original={};this.resources=[];this.shaderObjects=[];this.errors=[];this.events=[];this.queries=[];this.programs=new Map();this.ids=new WeakMap();this.nextId=1;this.phase='idle';this.probes=0;this.polls=0;this.complete=true;this.allDraws=0;this.coveringDraws=0;this.unsupported=[];this.locatingPublications=0;}
 id(o){if(o===null || o===undefined)return 0;if(!this.ids.has(o))this.ids.set(o,this.nextId++);return this.ids.get(o);}
 status(text){this.hooks.status?.(text);}
 note(reason){this.complete=false;reason=String(reason).slice(0,2048);if(this.unsupported.length<16 && !this.unsupported.includes(reason))this.unsupported.push(reason);}
 fail(error){this.complete=false;this.error=String(error?.stack||error);this.phase='failed';try{this.dispose();}catch(_){}this.hooks.finish?.(this.report());}
 start(){
  const g=this.gl;if(this.phase!=='idle')throw Error('Capture already started');
  if(g.isContextLost())throw Error('Context lost');
  this.contextAttributes=g.getContextAttributes();
  this.width=g.drawingBufferWidth;this.height=g.drawingBufferHeight;
  // Actual virtual FBO dimensions are supplied at the native boundary; backing
  // dimensions can differ. Replaced by notify() before the first publication.
  const copy=x=>Array.from(x);
  this.s={draw:g.getParameter(g.DRAW_FRAMEBUFFER_BINDING),read:g.getParameter(g.READ_FRAMEBUFFER_BINDING),
   viewport:copy(g.getParameter(g.VIEWPORT)),scissor:copy(g.getParameter(g.SCISSOR_BOX)),mask:copy(g.getParameter(g.COLOR_WRITEMASK)),
   depthMask:g.getParameter(g.DEPTH_WRITEMASK),depthFunc:g.getParameter(g.DEPTH_FUNC),depthRange:copy(g.getParameter(g.DEPTH_RANGE)),
   blend:[g.getParameter(g.BLEND_SRC_RGB),g.getParameter(g.BLEND_DST_RGB),g.getParameter(g.BLEND_SRC_ALPHA),g.getParameter(g.BLEND_DST_ALPHA)],
   equation:[g.getParameter(g.BLEND_EQUATION_RGB),g.getParameter(g.BLEND_EQUATION_ALPHA)],
   program:g.getParameter(g.CURRENT_PROGRAM),array:g.getParameter(g.ARRAY_BUFFER_BINDING),vao:g.getParameter(g.VERTEX_ARRAY_BINDING),
   cull:g.getParameter(g.CULL_FACE_MODE),frontFace:g.getParameter(g.FRONT_FACE),clearColor:copy(g.getParameter(g.COLOR_CLEAR_VALUE)),clearDepth:g.getParameter(g.DEPTH_CLEAR_VALUE),activeTexture:g.getParameter(g.ACTIVE_TEXTURE),enabled:new Set()};
  this.bindings=new Map();this.textureParameters=new Map();
  g.activeTexture(g.TEXTURE0);this.bindings.set(g.TEXTURE0,g.getParameter(g.TEXTURE_BINDING_2D));this.s.sampler=g.getParameter(g.SAMPLER_BINDING);g.activeTexture(this.s.activeTexture);
  for(const cap of [g.SCISSOR_TEST,g.DEPTH_TEST,g.BLEND,g.CULL_FACE,g.STENCIL_TEST,g.SAMPLE_ALPHA_TO_COVERAGE,g.DITHER,g.POLYGON_OFFSET_FILL,g.RASTERIZER_DISCARD,g.SAMPLE_COVERAGE])if(g.isEnabled(cap))this.s.enabled.add(cap);
  this.savedCurrentQuery=g.getQuery(g.ANY_SAMPLES_PASSED,g.CURRENT_QUERY);
  if(this.savedCurrentQuery)throw Error('Existing occlusion query; capture refuses nested queries');
  const wrap=(name,fn)=>{
   this.original[name]=g[name];const base=g[name].bind(g);this.raw[name]=base;
   g[name]=(...args)=>{
    let issued=false,originalError=null;
    const normal=(...a)=>{issued=true;try{return base(...a);}catch(e){originalError=e;throw e;}};
    try{return fn(args,normal);}catch(error){
     if(originalError===error || !['drawArrays','clear','blitFramebuffer'].includes(name))throw error;
     this.fail(error);if(!issued)return base(...args);
    }
   };
  };
  wrap('getError',(a,raw)=>this.errors.length?this.errors.shift():raw(...a));
  const track=(name,fn)=>wrap(name,(a,raw)=>{const out=raw(...a);fn(a);return out;});
  track('bindFramebuffer',a=>{if(a[0]===g.FRAMEBUFFER||a[0]===g.DRAW_FRAMEBUFFER)this.s.draw=a[1];if(a[0]===g.FRAMEBUFFER||a[0]===g.READ_FRAMEBUFFER)this.s.read=a[1];});
  for(const [name,key] of [['viewport','viewport'],['scissor','scissor'],['colorMask','mask'],['blendFuncSeparate','blend'],['blendEquationSeparate','equation'],['depthRange','depthRange']])track(name,a=>this.s[key]=a.slice());
  track('depthMask',a=>this.s.depthMask=a[0]);track('depthFunc',a=>this.s.depthFunc=a[0]);
  track('clearColor',a=>this.s.clearColor=a.slice());track('clearDepth',a=>this.s.clearDepth=a[0]);
  track('cullFace',a=>this.s.cull=a[0]);track('frontFace',a=>this.s.frontFace=a[0]);
  track('blendFunc',a=>this.s.blend=[a[0],a[1],a[0],a[1]]);track('blendEquation',a=>this.s.equation=[a[0],a[0]]);
  track('enable',a=>this.s.enabled.add(a[0]));track('disable',a=>this.s.enabled.delete(a[0]));
  track('useProgram',a=>this.s.program=a[0]);track('bindBuffer',a=>{if(a[0]===g.ARRAY_BUFFER)this.s.array=a[1];});track('bindVertexArray',a=>this.s.vao=a[0]);
  track('activeTexture',a=>this.s.activeTexture=a[0]);
  track('bindTexture',a=>{if(a[0]===g.TEXTURE_2D)this.bindings.set(this.s.activeTexture,a[1]);});
  track('texParameteri',()=>this.textureParameters.delete(this.bindings.get(this.s.activeTexture)));
  track('bindSampler',a=>{if(a[0]===0)this.s.sampler=a[1];});
  for(const name of ['uniform1i','uniform1f','uniform2f','uniform2fv','uniform2i','uniform3f','uniform1fv'])track(name,()=>{const p=this.programs.get(this.s.program);if(p)p.dirty=true;});
  this.buffers=new Map();
  this.layouts=new Map();
  const layout=()=>[0,1,2].map(i=>({buffer:g.getVertexAttrib(i,g.VERTEX_ATTRIB_ARRAY_BUFFER_BINDING),size:g.getVertexAttrib(i,g.VERTEX_ATTRIB_ARRAY_SIZE),type:g.getVertexAttrib(i,g.VERTEX_ATTRIB_ARRAY_TYPE),stride:g.getVertexAttrib(i,g.VERTEX_ATTRIB_ARRAY_STRIDE),offset:g.getVertexAttribOffset(i,g.VERTEX_ATTRIB_ARRAY_POINTER),enabled:g.getVertexAttrib(i,g.VERTEX_ATTRIB_ARRAY_ENABLED)}));
  this.layout=layout;this.layouts.set(this.s.vao,layout());
  track('vertexAttribPointer',a=>{const items=this.layouts.get(this.s.vao)||layout();items[a[0]]={buffer:this.s.array,size:a[1],type:a[2],stride:a[4],offset:a[5],enabled:items[a[0]]?.enabled};this.layouts.set(this.s.vao,items);});
  track('enableVertexAttribArray',a=>{const items=this.layouts.get(this.s.vao)||layout();if(items[a[0]])items[a[0]].enabled=true;this.layouts.set(this.s.vao,items);});
  track('disableVertexAttribArray',a=>{const items=this.layouts.get(this.s.vao)||layout();if(items[a[0]])items[a[0]].enabled=false;this.layouts.set(this.s.vao,items);});
  track('bufferSubData',a=>{if(a[0]===g.ARRAY_BUFFER)this.buffers.delete(this.s.array);});
  wrap('bufferData',(a,raw)=>{
   const out=raw(...a);
   if(this.phase==='recording' && a[0]===g.ARRAY_BUFFER && ArrayBuffer.isView(a[1])){
    const b=a[1],unit=b.BYTES_PER_ELEMENT||1,off=(a[3]||0)*unit,len=a[4]===undefined?b.byteLength-off:a[4]*unit;
    if(len>4096 || this.buffers.size>16){this.note('Vertex diagnostic byte/buffer budget exceeded');this.buffers.delete(this.s.array);}
    else this.buffers.set(this.s.array,new Uint8Array(b.buffer,b.byteOffset+off,len).slice());
   }return out;
  });
  wrap('drawArrays',(a,raw)=>this.draw(a,raw));
  for(const name of ['drawElements','drawArraysInstanced','drawElementsInstanced','drawRangeElements','clearBufferfv','clearBufferiv','clearBufferuiv','clearBufferfi','invalidateFramebuffer','invalidateSubFramebuffer'])if(g[name])wrap(name,(a,raw)=>{
   if(this.phase==='recording'){this.note('Unexpected '+name+'; no coverage inference');}
   return this.operation('unclassified-write',{method:name},raw,a,true);
  });
  wrap('clear',(a,raw)=>this.operation('clear',{bits:a[0]},raw,a,true));
  wrap('blitFramebuffer',(a,raw)=>{
   const publication=this.expectPresent && this.s.draw===null;
   if(publication && ['seed','locating'].includes(this.phase)){
    if(this.phase==='locating' && !this.mirror){
     const out=raw(...a);this.expectPresent=false;
     if(++this.locatingPublications>=3){this.selection={points:[],criterion:'mirror-region',reason:'No supported clipped background found in three publications; no coordinates invented'};this.phase='done';this.dispose();this.hooks.finish?.(this.report());}
     return out;
    }
    try{this.seed=this.readImage(this.s.read);this.selection=this.target==='mirror'?mirrorSelection(this.mirror):findBand(this.seed,this.width,this.height);this.front=this.id(this.s.read);}
    catch(error){raw(...a);this.fail(error);return;}
    const out=raw(...a);this.expectPresent=false;
    if(!this.selection.points.length && this.target==='sky'){
     this.seedCanvasSize=[g.drawingBufferWidth,g.drawingBufferHeight];this.seedCanvas=this.readImage(null,...this.seedCanvasSize);
     const candidate=findBand(this.seedCanvas,...this.seedCanvasSize),delta=this.seedCanvasSize[1]-this.height;
     this.selection.canvasCandidates=candidate.candidates;
     if(candidate.points.length){
      const points=candidate.points.map(p=>({x:p.x,y:p.y-delta}));
      if(points.every(p=>p.x>=0&&p.x<this.width&&p.y>=0&&p.y<this.height))this.selection={...candidate,points,origin:'default drawing buffer; coordinates mapped to virtual frame',canvasCandidates:candidate.candidates};
      else this.selection.reason='Black candidate exists outside the copied virtual rectangle; no invalid upstream coordinates invented';
     }
    }else this.selection.origin='virtual source framebuffer';
    if(!this.selection.points.length){this.phase='done';this.dispose();this.hooks.finish?.(this.report());return out;}
    try{this.allocate();this.phase='recording';this.hooks.recording?.();this.status('Capturing one frame…');}catch(error){this.fail(error);}return out;
   }
   if(publication && this.phase==='recording'){
    try{
     this.finalSource=this.readImage(this.s.read);this.finalSourceId=this.id(this.s.read);
     const out=this.operation('presentation-copy',{rect:a.slice(),source:this.id(this.s.read)},raw,a,true);
     this.canvasSize=[g.drawingBufferWidth,g.drawingBufferHeight];
     this.finalCanvas=this.readImage(null,...this.canvasSize);this.expectPresent=false;this.phase='pending';this.hooks.pending?.();this.collect();return out;
    }catch(error){this.fail(error);return;}
   }
   const out=this.operation('blit',{rect:a.slice(),source:this.id(this.s.read)},raw,a,true);
   if(publication)this.expectPresent=false;
   if(this.phase==='pending' && this.s.draw===null)this.collect();return out;
  });
  this.phase=this.target==='mirror'?'locating':'seed';this.status(this.target==='mirror'?'Locating the actual mirror clip…':'Locating a black band in the next presented frame…');
 }
 notify(width,height,cpu){
  if(width<=0||height<=0||width*height>4194304)throw Error('Capture extent exceeds explicit 4M-pixel diagnostic budget');
  if(['seed','locating'].includes(this.phase)){this.width=width;this.height=height;}
  if(this.width!==width||this.height!==height)throw Error('Resolution changed during capture');
  if(cpu)this.cpu=cpu;this.expectPresent=true;
 }
 restore(){
  const g=this.gl,r=this.raw,s=this.s;
  r.bindFramebuffer(g.READ_FRAMEBUFFER,s.read);r.bindFramebuffer(g.DRAW_FRAMEBUFFER,s.draw);
  r.useProgram(s.program);r.colorMask(...s.mask);r.depthMask(s.depthMask);r.scissor(...s.scissor);
  for(const cap of [g.SCISSOR_TEST,g.DEPTH_TEST,g.BLEND]) (s.enabled.has(cap)?r.enable:r.disable)(cap);
 }
 readImage(fbo,width=this.width,height=this.height){
  if(width*height>4194304)throw Error('Image exceeds explicit 4M-pixel diagnostic budget');
  const g=this.gl,r=this.raw,p=new Uint8Array(width*height*4);
  this.readPixels(fbo,0,0,width,height,p);
  const error=this.raw.getError();if(error!==g.NO_ERROR){this.errors.push(error);throw Error('Capture image read GL error0x'+error.toString(16));}
  const top=new Uint8Array(p.length);for(let y=0;y<height;y++)top.set(p.subarray((height-1-y)*width*4,(height-y)*width*4),y*width*4);return top;
 }
 readPixels(fbo,x,y,w,h,p){
  this.readbackCount=(this.readbackCount||0)+1;
  const g=this.gl,r=this.raw,keys=[g.PACK_ALIGNMENT,g.PACK_ROW_LENGTH,g.PACK_SKIP_PIXELS,g.PACK_SKIP_ROWS],saved=keys.map(k=>g.getParameter(k));
  const pack=g.getParameter(g.PIXEL_PACK_BUFFER_BINDING);g.bindBuffer(g.PIXEL_PACK_BUFFER,null);
  try{keys.forEach((k,i)=>g.pixelStorei(k,i?0:1));r.bindFramebuffer(g.READ_FRAMEBUFFER,fbo);g.readPixels(x,y,w,h,g.RGBA,g.UNSIGNED_BYTE,p);}
  finally{keys.forEach((k,i)=>g.pixelStorei(k,saved[i]));g.bindBuffer(g.PIXEL_PACK_BUFFER,pack);r.bindFramebuffer(g.READ_FRAMEBUFFER,this.s.read);}
 }
 allocate(){
  const g=this.gl,r=this.raw,texture=g.getParameter(g.TEXTURE_BINDING_2D);
  const target=(w,h)=>{const t=g.createTexture(),f=g.createFramebuffer();this.resources.push({f,t});r.bindTexture(g.TEXTURE_2D,t);g.texImage2D(g.TEXTURE_2D,0,g.RGBA8,w,h,0,g.RGBA,g.UNSIGNED_BYTE,null);r.bindFramebuffer(g.FRAMEBUFFER,f);g.framebufferTexture2D(g.FRAMEBUFFER,g.COLOR_ATTACHMENT0,g.TEXTURE_2D,t,0);if(g.checkFramebufferStatus(g.FRAMEBUFFER)!==g.FRAMEBUFFER_COMPLETE)throw Error('Diagnostic color FBO incomplete');return {f,t};};
  this.history=target(9,MAX_EVENTS);this.scratch=target(this.width,this.height);r.bindTexture(g.TEXTURE_2D,texture);this.restore();
  const vs=`#version 300 es\nprecision highp float;layout(location=0) in vec4 position;uniform vec2 viewport;void main(){float q=position.w;vec2 n=vec2(2.0*position.x/viewport.x-1.0,1.0-2.0*position.y/viewport.y);gl_Position=vec4(n,position.z*2.0-1.0,1.0)/q;}`;
  const fs=`#version 300 es\nprecision highp float;out vec4 result;void main(){result=vec4(1);}`;
  const compile=(type,source)=>{const shader=g.createShader(type);this.shaderObjects.push(shader);g.shaderSource(shader,source);g.compileShader(shader);if(!g.getShaderParameter(shader,g.COMPILE_STATUS))throw Error(g.getShaderInfoLog(shader));return shader;};
  const a=compile(g.VERTEX_SHADER,vs),b=compile(g.FRAGMENT_SHADER,fs);this.coverProgram=g.createProgram();g.attachShader(this.coverProgram,a);g.attachShader(this.coverProgram,b);g.linkProgram(this.coverProgram);g.deleteShader(a);g.deleteShader(b);this.shaderObjects=[];
  if(!g.getProgramParameter(this.coverProgram,g.LINK_STATUS))throw Error(g.getProgramInfoLog(this.coverProgram));this.coverViewport=g.getUniformLocation(this.coverProgram,'viewport');
 }
 uniforms(){
  const g=this.gl,p=this.s.program;
  if(!this.programs.has(p)){
   const names=['viewport','combine','alphaFunction','alphaReference','fogEnabled','fogTable[0]','fogColor','tex'];const locations={};
   for(const name of names)locations[name]=g.getUniformLocation(p,name);
   const shaders=(g.getAttachedShaders(p)||[]).map(s=>g.getShaderSource(s)||'').join('\n');
   // Never apply this window-coordinate coverage oracle to an unknown shader.
   const recognized=shaders.includes('affineColor=color/q') && shaders.includes('gl_Position=vec4(ndc,position.z*2.0-1.0,1.0)/q');
   this.programs.set(p,{locations,recognized,hash:fnv(new TextEncoder().encode(shaders)),dirty:true});
  }
  const info=this.programs.get(p);
  if(info.dirty){const values={};for(const [name,loc] of Object.entries(info.locations)){const v=loc===null?null:g.getUniform(p,loc);values[name]=ArrayBuffer.isView(v)?Array.from(v):v;}info.values=values;info.dirty=false;}
  return {info,values:info.values};
 }
 snapshot(){const s=this.s;return {drawFBO:this.id(s.draw),readFBO:this.id(s.read),program:this.id(s.program),vao:this.id(s.vao),viewport:s.viewport.slice(),scissor:s.scissor.slice(),scissorEnabled:s.enabled.has(this.gl.SCISSOR_TEST),colorMask:s.mask.slice(),clearColor:s.clearColor.slice(),clearDepth:s.clearDepth,depthTest:s.enabled.has(this.gl.DEPTH_TEST),depthFunction:s.depthFunc,depthWrite:s.depthMask,depthRange:s.depthRange.slice(),blendEnabled:s.enabled.has(this.gl.BLEND),blend:s.blend.slice(),equation:s.equation.slice(),cullEnabled:s.enabled.has(this.gl.CULL_FACE),cull:s.cull,frontFace:s.frontFace,enabledCapabilities:Array.from(s.enabled)};}
 textureState(unit){
  const g=this.gl,r=this.raw,index=g.TEXTURE0+(unit||0),old=this.s.activeTexture;
  r.activeTexture(index);let texture=this.bindings.get(index);
  if(texture===undefined){texture=g.getParameter(g.TEXTURE_BINDING_2D);this.bindings.set(index,texture);}
  if(texture && !this.textureParameters.has(texture))this.textureParameters.set(texture,{min:g.getTexParameter(g.TEXTURE_2D,g.TEXTURE_MIN_FILTER),mag:g.getTexParameter(g.TEXTURE_2D,g.TEXTURE_MAG_FILTER),wrapS:g.getTexParameter(g.TEXTURE_2D,g.TEXTURE_WRAP_S),wrapT:g.getTexParameter(g.TEXTURE_2D,g.TEXTURE_WRAP_T),baseLevel:g.getTexParameter(g.TEXTURE_2D,g.TEXTURE_BASE_LEVEL),maxLevel:g.getTexParameter(g.TEXTURE_2D,g.TEXTURE_MAX_LEVEL)});
  const sampler=g.getParameter(g.SAMPLER_BINDING);r.activeTexture(old);
  if(sampler){this.note('Sampler object overrides texture parameters');}
  return {unit:unit||0,texture:this.id(texture),sampler:this.id(sampler),parameters:this.textureParameters.get(texture)||null};
 }
 copy(fbo,event,slot,points){
  const g=this.gl,r=this.raw;r.disable(g.SCISSOR_TEST);r.bindFramebuffer(g.READ_FRAMEBUFFER,fbo);r.bindFramebuffer(g.DRAW_FRAMEBUFFER,this.history.f);
  for(const index of points){const p=this.selection.points[index],y=this.height-1-p.y;r.blitFramebuffer(p.x,y,p.x+1,y+1,index*3+slot,event,index*3+slot+1,event+1,g.COLOR_BUFFER_BIT,g.NEAREST);}this.restore();
 }
 operation(kind,detail,raw,args,all){
  if(this.phase!=='recording')return raw(...args);
  if(this.events.length===MAX_EVENTS){this.complete=false;return raw(...args);}
  const e={kind,...detail,state:this.snapshot(),points:all?this.selection.points.map((_,i)=>i):detail.points};
  e.index=this.events.length;this.copy(this.s.draw,e.index,0,e.points);const out=raw(...args);this.copy(this.s.draw,e.index,1,e.points);this.events.push(e);return out;
 }
 draw(a,raw){
  if(this.phase==='locating'){
   const candidate=this.s.enabled.has(this.gl.SCISSOR_TEST)?mirrorRegion(this.s.scissor,this.width,this.height):null;
   if(candidate){const u=this.uniforms();if(u.info.recognized&&u.values.combine?.length===2&&u.values.combine.every(v=>v===0)){
    if(this.mirror&&JSON.stringify(this.mirror)!==JSON.stringify(candidate)){this.ambiguousMirror=true;this.mirror=null;}
    else if(!this.ambiguousMirror)this.mirror=candidate;
   }}
   return raw(...a);
  }
  if(this.phase!=='recording')return raw(...a);++this.allDraws;
  const g=this.gl,layout=this.layouts.get(this.s.vao)||this.layout();this.layouts.set(this.s.vao,layout);
  const bytes=this.buffers.get(layout[0]?.buffer);
  const unknown=reason=>{this.note(reason);return this.operation('unclassified-draw',{reason},raw,a,true);};
  if(!bytes || bytes.byteLength<32)return unknown('Missing captured vertex upload');
  if(layout[0].stride!==40 || layout[0].offset!==0 || layout[0].size!==4 || layout[0].type!==g.FLOAT || !layout[0].enabled || layout[1].buffer!==layout[0].buffer || layout[1].stride!==40 || layout[1].offset!==16 || layout[1].size!==4 || !layout[1].enabled)return unknown('Actual VAO layout differs from GPUVertex');
  const tail=new DataView(bytes.buffer,bytes.byteOffset+bytes.byteLength-32,32);
  if(tail.getUint32(0,true)!==MAGIC || tail.getUint32(4,true)!==1)return unknown('Draw without native metadata packet');
  const count=a[2],data=new DataView(bytes.buffer,bytes.byteOffset,bytes.byteLength),vertices=[];
  if(a[1]!==0 || ![g.TRIANGLES,g.TRIANGLE_STRIP].includes(a[0]) || count*40+32!==bytes.byteLength || tail.getUint32(28,true)!==count)return unknown('Unexpected primitive/layout');
  for(let i=0;i<count;i++)vertices.push(Array.from({length:10},(_,n)=>data.getFloat32(i*40+n*4,true)));
  const u=this.uniforms();
  if(!u.info.recognized || !u.values.viewport)return unknown('Unknown shader; coverage not assumed');
  if(this.target==='mirror'&&!this.mirrorObserved&&this.s.enabled.has(g.SCISSOR_TEST)&&u.values.combine?.every(v=>v===0)&&JSON.stringify(mirrorRegion(this.s.scissor,this.width,this.height))===JSON.stringify(this.mirror))this.mirrorObserved=true;
  if(u.values.combine?.some(Boolean) && (layout[2].buffer!==layout[0].buffer || layout[2].stride!==40 || layout[2].offset!==32 || layout[2].size!==2 || !layout[2].enabled))return unknown('Actual textured VAO layout differs from GPUVertex');
  const [vw,vh]=u.values.viewport,[x,y,w,h]=this.s.viewport;
  const screen=vertices.map(v=>[x+v[0]/vw*w,this.height-(y+(1-v[1]/vh)*h)]);
  const native=tail.getUint32(8,true),call=tail.getUint32(12,true);
  let quad=null;
  if(native===0x1003480){
   if(this.quadPending?.call!==call)this.quadPending={native:'0x1003480',call,triangles:[]};
   quad=this.quadPending;if(quad.triangles.length<2)quad.triangles.push({primitive:tail.getUint32(16,true),vertices,screen});
   else{this.note('Native quad emitted more than its verified two triangles');}
  }
  const triangles=a[0]===g.TRIANGLES?[[0,1,2]]:[[0,1,2],[2,1,3]];
  const points=this.selection.points.map((p,i)=>triangles.some(t=>contains(t.map(n=>screen[n]),p.x+.5,p.y+.5))?i:-1).filter(i=>i>=0);
  if(!points.length)return raw(...a);++this.coveringDraws;
  if(this.events.length===MAX_EVENTS){this.complete=false;return raw(...a);}
  const e={index:this.events.length,kind:'draw',mode:a[0],native:'0x'+native.toString(16),nativeCall:call,primitive:tail.getUint32(16,true),target:tail.getUint32(20,true),source:tail.getUint32(24,true),state:this.snapshot(),uniforms:u.values,texture:this.textureState(u.values.tex),shader:u.info.hash,vertices,screen,quad,points,tests:{}};
  this.copy(this.s.draw,e.index,0,points);
  if(this.probes+points.length<=MAX_PROBES && !this.s.enabled.has(g.STENCIL_TEST) && !this.s.enabled.has(g.SAMPLE_ALPHA_TO_COVERAGE)){
   try{for(const point of points)this.probe(e,point,a,u);}catch(error){this.note(error);this.restore();}
  }else{this.complete=false;e.probeLimitOrUnsupportedState=true;}
  const out=raw(...a);this.copy(this.s.draw,e.index,1,points);this.events.push(e);return out;
 }
 probe(e,index,a,u){
  const g=this.gl,r=this.raw,p=this.selection.points[index],y=this.height-1-p.y;
  const query=(name,program,depth)=>{
   const q=g.createQuery();this.queries.push(q);e.tests[index]??={};e.tests[index][name]=this.queries.length-1;
   r.bindFramebuffer(g.DRAW_FRAMEBUFFER,this.s.draw);r.useProgram(program);r.colorMask(false,false,false,false);r.depthMask(false);r.enable(g.SCISSOR_TEST);r.scissor(p.x,y,1,1);
   (depth?r.enable:r.disable)(g.DEPTH_TEST);
   if(program===this.coverProgram)g.uniform2fv(this.coverViewport,u.values.viewport);
   g.beginQuery(g.ANY_SAMPLES_PASSED,q);r.drawArrays(...a);g.endQuery(g.ANY_SAMPLES_PASSED);
  };
  // Queries precede the real draw: LESS must see the original depth, not the
  // depth just written by that draw. All probes suppress real color/Z writes.
  query('rasterWithoutScissor',this.coverProgram,false);
  query('alphaWithoutDepthOrScissor',this.s.program,false);
  query('alphaAndDepthWithoutScissor',this.s.program,this.s.enabled.has(g.DEPTH_TEST));
  r.bindFramebuffer(g.DRAW_FRAMEBUFFER,this.scratch.f);r.useProgram(this.s.program);r.disable(g.DEPTH_TEST);r.disable(g.BLEND);r.colorMask(true,true,true,true);r.depthMask(false);r.scissor(p.x,y,1,1);
  g.uniform1i(u.info.locations.alphaFunction,7);r.drawArrays(...a);g.uniform1i(u.info.locations.alphaFunction,u.values.alphaFunction);
  this.copy(this.scratch.f,e.index,2,[index]);this.restore();++this.probes;
 }
 collect(){
  const g=this.gl;
  if(this.queries.length && !g.getQueryParameter(this.queries[this.queries.length-1],g.QUERY_RESULT_AVAILABLE)){
   if(++this.polls<60)return;this.complete=false;this.queryTimeout=true;
  }else this.queryResults=this.queries.map(q=>Boolean(g.getQueryParameter(q,g.QUERY_RESULT)));
  const p=new Uint8Array(9*MAX_EVENTS*4);this.readPixels(this.history.f,0,0,9,MAX_EVENTS,p);
  const error=this.raw.getError();if(error!==g.NO_ERROR){this.errors.push(error);this.complete=false;this.error='History read error0x'+error.toString(16);}
  for(const e of this.events){e.samples={};for(const i of e.points){const sample=slot=>Array.from(p.subarray((e.index*9+i*3+slot)*4,(e.index*9+i*3+slot+1)*4));e.samples[i]={before:sample(0),after:sample(1)};if(e.tests?.[i])e.samples[i].sourceRGBA8=sample(2);
   if(e.tests?.[i] && this.queryResults)for(const [key,q] of Object.entries(e.tests[i]))e.tests[i][key]=this.queryResults[q];else if(e.tests?.[i])e.tests[i].pending=true;}
   for(const t of Object.values(e.tests||{}))if(!t.pending && ((t.alphaWithoutDepthOrScissor&&!t.rasterWithoutScissor)||(t.alphaAndDepthWithoutScissor&&!t.alphaWithoutDepthOrScissor))){this.note('GPU coverage/query oracles disagree; no rejection conclusion');}
  }
  this.phase='done';this.dispose();this.hooks.finish?.(this.report());
 }
 image(p,width=this.width,height=this.height){
  if(!p)return null;
  // Canvas2D premultiplication irreversibly removes RGB at alpha=0. Export an
  // explicitly opaque diagnostic RGB view, retaining raw alpha separately.
  let zeroAlphaPixels=0,nonopaquePixels=0;for(let i=3;i<p.length;i+=4){if(p[i]===0)++zeroAlphaPixels;if(p[i]!==255)++nonopaquePixels;}
  let png=null;try{const canvas=document.createElement('canvas');canvas.width=width;canvas.height=height;const ctx=canvas.getContext('2d');const image=ctx.createImageData(width,height);image.data.set(p);for(let i=3;i<image.data.length;i+=4)image.data[i]=255;ctx.putImageData(image,0,0);png=canvas.toDataURL('image/png');}catch(_){}
  if(png && png.length>2097152){png=null;this.imageOmitted=true;}
  return {width,height,rgbaHash:fnv(p),png,omitted:!png,pngInterpretation:'opaque RGB diagnostic view; original alpha is NOT applied',zeroAlphaPixels,nonopaquePixels};
 }
 report(){
  if(this.finalSource&&this.target==='mirror'&&!this.mirrorObserved)this.note('Target clipped background was not observed in the recorded frame');
  if(this.cpu?.truncated){this.note('CPU rejection storage truncated');}
  if(this.cpu && !this.cpu.synthetic && this.cpu.attempted-this.cpu.culled!==this.allDraws){this.note('Native submission/WebGL draw totals differ; coverage completeness not established');}
  const pointPixels=(p,canvas=false)=>p?this.selection?.points.map(t=>{const w=canvas?this.canvasSize[0]:this.width,y=canvas?t.y+this.canvasSize[1]-this.height:t.y;return y<0||t.x>=w?null:Array.from(p.subarray((y*w+t.x)*4,(y*w+t.x+1)*4));}):null;
  let copyDifferent=null,alphaDifferent=null;if(this.finalSource && this.finalCanvas){copyDifferent=0;alphaDifferent=0;const [cw,ch]=this.canvasSize;for(let y=0;y<this.height;y++)for(let x=0;x<this.width;x++){const row=y+ch-this.height;if(row<0||x>=cw||[0,1,2].some(c=>this.finalSource[(y*this.width+x)*4+c]!==this.finalCanvas[(row*cw+x)*4+c]))++copyDifferent;if(row<0||x>=cw||this.finalSource[(y*this.width+x)*4+3]!==this.finalCanvas[(row*cw+x)*4+3])++alphaDifferent;}}
  const images={seed:this.image(this.seed),seedCanvas:this.seedCanvas?this.image(this.seedCanvas,...this.seedCanvasSize):null,frame:this.image(this.finalSource),canvas:copyDifferent===0?{png:null,reason:'Identical RGB copy; duplicate PNG omitted'}:this.finalCanvas?this.image(this.finalCanvas,...this.canvasSize):null};
  let characters=0;for(const key of ['frame','seedCanvas','seed','canvas'])if(images[key]?.png){if(characters+images[key].png.length>4194304){images[key].png=null;images[key].omitted=true;}else characters+=images[key].png.length;}
  const matches=this.finalSource?this.selection.points.map(t=>this.target==='mirror'?!!this.mirrorObserved:this.selection.criterion==='zero-alpha'?this.finalSource[(t.y*this.width+t.x)*4+3]===0:black(this.finalSource,(t.y*this.width+t.x)*4)):null;
  return {version:2,target:this.target,mirrorObservedInRecordedFrame:!!this.mirrorObserved,status:this.phase,complete:this.complete&&!!this.finalSource,traceRecorded:!!this.finalSource,error:this.error||null,contextAttributes:this.contextAttributes||null,coordinates:'integer virtual framebuffer pixels, top-left; WebGL sample=(x,height-1-y); viewport/scissor are bottom-left GL; canvas top y=virtual y+canvasHeight-virtualHeight; no CSS/DPR rescaling',width:this.width,height:this.height,canvasSize:this.canvasSize,selection:this.selection||null,allDraws:this.allDraws,coveringDraws:this.coveringDraws,events:this.events,cpu:this.cpu||null,probes:this.probes,cpuReadbacks:this.readbackCount||0,queryTimeout:!!this.queryTimeout,unsupported:Array.from(new Set(this.unsupported)).slice(0,16),seedFrontFBO:this.front,finalFrontFBO:this.finalSourceId,seedPointPixels:pointPixels(this.seed),finalPointPixels:pointPixels(this.finalSource),canvasPointPixels:pointPixels(this.finalCanvas,true),candidateStillBlack:this.finalSource?this.selection.points.map(t=>black(this.finalSource,(t.y*this.width+t.x)*4)):null,candidateStillMatches:matches,candidateMatchMeaning:this.target==='mirror'?'Same clipped background observed again; no assumption that a pixel is black or a material is faulty':'Selected RGB-black or zero-alpha predicate',presentationDifferentRGBPixels:copyDifferent,presentationDifferentAlphaPixels:alphaDifferent,images,limits:{events:MAX_EVENTS,pointProbes:MAX_PROBES,queryPollPublications:60,regionDiscoveryPublications:3,pngCharactersPerImage:2097152,pngCharactersTotal:4194304,retainedCaptures:1},readbacks:'source seed (+default fallback if needed), final source/default images, compact history; no CPU pixel read or query-result wait per draw',scope:'real WebGL commands within one native publication interval including SDK offscreen publication if present; pre-SDL-swap drawing buffer, not compositor screenshot'};
 }
 dispose(){
  const g=this.gl;if(this.raw.bindFramebuffer)this.restore();
  for(const [name,fn] of Object.entries(this.original))g[name]=fn;
  if(this.errors.length){const errors=this.errors,original=this.original.getError,raw=this.raw.getError;g.getError=function(){if(errors.length)return errors.shift();g.getError=original;return raw();};}
  for(const q of this.queries)g.deleteQuery(q);
  for(const target of this.resources){g.deleteFramebuffer(target.f);g.deleteTexture(target.t);}this.resources=[];
  for(const shader of this.shaderObjects)g.deleteShader(shader);this.shaderObjects=[];
  if(this.coverProgram)g.deleteProgram(this.coverProgram);
 }
 cancel(){this.phase='cancelled';this.complete=false;this.dispose();this.hooks.finish?.(this.report());}
}
function launcher(Module,ui){
 let current=null,waiting=false,sequence=0,requestedAt=null;const captures=[];
 const status=text=>ui.status(text);
 const finish=result=>{
  waiting=false;result.captureId=sequence;result.requestedAt=requestedAt;captures.splice(0,captures.length,result);
  Module._nfs_glide3_capture_disarm();
  ui.finished(result);status(result.status==='done'?(result.selection?.points.length?(result.complete?'Capture ready — Download log':'Capture partial — Download log'):'Capture target not found — Download log'):result.status==='cancelled'?'Capture cancelled':'Capture failed — Download log');
 };
 const controller={
  captures,
  toggle(){
   if(waiting){if(current && !['done','failed','cancelled'].includes(current.phase))current.cancel();else{waiting=false;Module._nfs_glide3_capture_disarm();ui.finished({status:'cancelled'});status('Capture cancelled');}return false;}
   if(Module._nfs_glide3_capture_arm()!==1){status('Capture request already pending');return false;}
   waiting=true;current=null;++sequence;requestedAt=new Date().toISOString();status('Waiting for active racing and a native pageflip…');return true;
  },
  begin(gl,width,height){
   if(!waiting)return;
   current=new Capture(gl,{status,recording:()=>Module._nfs_glide3_capture_record(),finish},ui.target||'sky');
   try{current.start();current.notify(width,height);}catch(error){current.fail(error);}
  },
  boundary(width,height,cpu){if(current)try{current.notify(width,height,cpu);}catch(error){current.fail(error);}},
  fail(error){if(current)current.fail(error);else finish({version:1,status:'failed',complete:false,error});},
  poll(){if(current?.phase==='pending')current.collect();},
  pending(){return waiting;}
 };
 return controller;
}
root.NfsFrameCapture={Capture,launcher,findBand,mirrorRegion,mirrorSelection,contains,fnv,MAGIC};
if(typeof module!=='undefined' && module.exports)module.exports=root.NfsFrameCapture;
})(globalThis);

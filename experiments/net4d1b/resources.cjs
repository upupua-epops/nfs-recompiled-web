'use strict';
const fs=require('node:fs'),path=require('node:path'),assert=require('node:assert/strict'),crypto=require('node:crypto');
// Copies only immutable resource inputs into private MEMFS. No host filesystem
// mounting, config.dat/save/records copying, migration or persistence APIs.
module.exports=function stageResources(FS,assets,menu=true,{audit=true,ownBuffers=false}={}){
 const records=[];
 function copy(relative){
  const source=path.join(assets,relative);assert(fs.statSync(source).isFile());
  const data=fs.readFileSync(source);
  FS.mkdirTree(path.posix.dirname('/game/'+relative));
  // The dedicated HOST owns these new buffers in its private process and MEMFS.
  FS.writeFile('/game/'+relative,data,{canOwn:ownBuffers});
  if(audit) records.push({path:relative,bytes:data.length,sha256:crypto.createHash('sha256').update(data).digest('hex')});
 }
 function tree(relative){
  for(const entry of fs.readdirSync(path.join(assets,relative),{withFileTypes:true})){
   const next=relative+'/'+entry.name;if(entry.isDirectory())tree(next);else if(entry.isFile())copy(next);else throw Error('No resource symlinks');
  }
 }
 tree('gamedata/carmodel');copy('nfs3.ini');
 if(menu){tree('fedata/menus');copy('fedata/text/text.eng');}
 for(const directory of ['fedata/config','fedata/stats/carspecs','fedata/save'])FS.mkdirTree('/game/'+directory);
 return {filesystem:'private MEMFS copies; no host mounts or IndexedDB',records};
};

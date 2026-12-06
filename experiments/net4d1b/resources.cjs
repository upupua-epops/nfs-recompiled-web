'use strict';
const fs=require('node:fs'),path=require('node:path'),assert=require('node:assert/strict'),crypto=require('node:crypto');
// Copies only immutable resource inputs into private MEMFS. No host filesystem
// mounting, config.dat/save/records copying, migration or persistence APIs.
module.exports=function stageResources(FS,assets,menu=true,{audit=true,ownBuffers=false,carAssets=null}={}){
 const records=[];
 function copy(relative){
  const source=path.join(assets,relative);assert(fs.statSync(source).isFile());
  const data=fs.readFileSync(source);
  FS.mkdirTree(path.posix.dirname('/game/'+relative));
  // The dedicated HOST owns these new buffers in its private process and MEMFS.
  FS.writeFile('/game/'+relative,data,{canOwn:ownBuffers});
  if(audit) records.push({path:relative,bytes:data.length,sha256:crypto.createHash('sha256').update(data).digest('hex')});
 }
 function stageCar(relative){
  const guest='/game/'+relative;
  const bytes=carAssets.stage(guest,path.join(assets,relative));
  if(audit) records.push({path:relative,bytes,sha256:carAssets.sha256(guest)});
 }
 function tree(relative,stage=copy){
  for(const entry of fs.readdirSync(path.join(assets,relative),{withFileTypes:true})){
   const next=relative+'/'+entry.name;if(entry.isDirectory())tree(next,stage);else if(entry.isFile())stage(next);else throw Error('No resource symlinks');
  }
 }
 tree('gamedata/carmodel',carAssets?stageCar:copy);copy('nfs3.ini');
 if(menu){tree('fedata/menus');copy('fedata/text/text.eng');}
 for(const directory of ['fedata/config','fedata/stats/carspecs','fedata/save'])FS.mkdirTree('/game/'+directory);
 return {filesystem:carAssets?'private FS with read-only car assets':'private MEMFS copies; no host mounts or IndexedDB',records};
};

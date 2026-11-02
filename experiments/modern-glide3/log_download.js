// Download only already collected JS evidence, synchronously inside the click.
// No guest/WASM calls, VM locks, polling, summary generation or async activation.
(function(root){
 'use strict';
 function create(options){
  const {record,now=()=>performance.now(),environment=root}=options;
  const history=new Array(120);let next=0,used=0,last=null,lastError=null,sequence=0;
  function remember(lines){history[next]=lines.slice();next=(next+1)%history.length;used=Math.min(used+1,history.length);}
  function summary(text){
   if(typeof text!=='string'||text.length>16384)throw Error('Invalid bounded race summary');
   const value=JSON.parse(text);
   if(!value.total||!value.configurationTotal)throw Error('Race summary not published');
   if(last?.text===text){lastError=null;return;} // Keep the original observation time.
   last={text,at:now(),sequence:++sequence};lastError=null;
  }
  function failure(stage,error){lastError={stage,error:String(error)};}
  function save(){
   // This function must finish the native anchor click before returning. A
   // missing/broken final summary must never prevent the raw evidence download.
   let summaryState='missing',age=null;
   if(last){summaryState=lastError?'cached-after-summary-error':'last-coherent-periodic';age=Math.max(0,now()-last.at);
    record('[race-clock-final]',last.text,'fresh=false source=last-coherent-periodic cachedForMs='+age.toFixed(3));
   }
   record('[log-download]',JSON.stringify({summary:summaryState,summaryError:lastError,cachedForMs:age,
    finalOnDemand:false,note:'No guest call or wait during download; cachedForMs is time since first JS observation, not publication age; summary may precede click by two publication intervals or longer if collection failed',
    retainedDiagnosticWindows:used,maximumDiagnosticWindows:history.length}));
   const lines=[];const unique=new Set();
   const add=line=>{if(typeof line==='string'&&!unique.has(line)){unique.add(line);lines.push(line);}};
   try{for(const line of options.lines())add(line);}catch(error){add('[log-download-records-error] '+String(error));}
   for(let i=0;i<used;++i)for(const line of history[(next-used+i+history.length)%history.length])add(line);
   lines.sort((a,b)=>a.slice(0,24).localeCompare(b.slice(0,24))); // Stable ties retain command/error order.
   const parts=[];for(const line of lines)parts.push(line,'\n');
   try{
    for(const evidence of options.evidence?.()||[]){
     try{parts.push('[frame-capture-evidence] ',JSON.stringify(evidence),'\n');}
     catch(error){parts.push('[log-download-evidence-error] ',String(error),'\n');}
    }
   }catch(error){parts.push('[log-download-evidence-error] ',String(error),'\n');}
   // Blob parts avoid a second giant joined/concatenated copy of a large log.
   let url,anchor;
   try{
    url=environment.URL.createObjectURL(new environment.Blob(parts,{type:'text/plain;charset=utf-8'}));
    anchor=environment.document.createElement('a');anchor.href=url;anchor.download=options.build+'-browser-log.txt';anchor.hidden=true;
    environment.document.body?.appendChild(anchor);anchor.click();
    options.status?.('Download requested — '+(last?'last coherent summary included':'summary missing; available logs included'));
   }catch(error){record('[log-download-error]',String(error));options.status?.('Download failed: '+String(error));return false;}
   finally{anchor?.remove?.();if(url)environment.setTimeout(()=>environment.URL.revokeObjectURL(url),60000);}
   return true; // Requested, not confirmation that the browser saved the file.
  }
  return {summary,failure,remember,save};
 }
 root.NfsGlide3LogDownload={create};
})(typeof globalThis!=='undefined'?globalThis:this);

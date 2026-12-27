/* DARKZ DEVICE CENTER / BUILD 017 - read-only scanner */
(()=> {
 const $=s=>document.querySelector(s),page=$('#device-center'); if(!page)return;
 const state={rootName:'',files:[],dirs:[],totalBytes:0,roms:0,ports:0,systems:[],method:''};
 const fmt=n=>{if(!Number.isFinite(n)||n<0)return '—';const u=['B','KB','MB','GB','TB'];let i=0;while(n>=1024&&i<u.length-1){n/=1024;i++}return n.toFixed(i?1:0)+' '+u[i]};
 const esc=s=>String(s).replace(/[&<>"']/g,c=>({'&':'&amp;','<':'&lt;','>':'&gt;','"':'&quot;',"'":'&#39;'}[c]));
 function reset(){Object.assign(state,{rootName:'',files:[],dirs:[],totalBytes:0,roms:0,ports:0,systems:[],method:''})}
 function classify(){
  const known=['gba','gbc','gb','nes','famicom','snes','sfc','n64','psx','ps1','psp','nds','3ds','megadrive','genesis','arcade','mame','ports','bios','saves','images'];
  const roots=new Set(state.dirs.map(p=>p.split('/')[0].toLowerCase()));
  state.systems=known.filter(k=>roots.has(k)||[...roots].some(x=>x.includes(k)));
  const romExt=/\.(gba|gbc|gb|nes|sfc|smc|z64|n64|v64|chd|cue|bin|iso|pbp|cso|nds|3ds|zip|7z)$/i,portExt=/\.(sh|zip|pak|opk)$/i;
  state.roms=state.files.filter(f=>romExt.test(f.name)&&!/(bios|firmware)/i.test(f.path)).length;
  state.ports=state.files.filter(f=>portExt.test(f.name)&&/(port|ports|arkos|easyroms)/i.test(f.path)).length;
 }
 function render(){
  const recognized=['roms','bios','ports','easyroms','saves','images'].filter(x=>state.dirs.some(d=>d.toLowerCase()===x));
  $('#dcStatus').innerHTML='<i></i> '+(state.rootName?'CARTÃO / PASTA ANALISADO':'AGUARDANDO SELEÇÃO');
  $('#dcRootName').textContent=state.rootName||'Nenhum cartão selecionado';
  $('#dcFileCount').textContent=state.files.length.toLocaleString('pt-BR');$('#dcUsed').textContent=fmt(state.totalBytes);
  $('#dcRomCount').textContent=state.roms.toLocaleString('pt-BR');$('#dcPortCount').textContent=state.ports.toLocaleString('pt-BR');$('#dcSystemCount').textContent=state.systems.length.toString();
  $('#dcStructure').innerHTML=recognized.length?recognized.map(x=>'<div class="dc-row"><div><b>'+esc(x.toUpperCase())+'</b><small>Diretório encontrado na raiz</small></div><span class="dc-chip">DETECTADO</span></div>').join(''):'<div class="dc-empty">Nenhuma estrutura conhecida detectada ainda.</div>';
  $('#dcSystems').innerHTML=state.systems.length?state.systems.map(x=>'<span class="dc-chip">'+esc(x.toUpperCase())+'</span>').join(' '):'<span class="muted">Nenhum sistema identificado pela estrutura das pastas.</span>';
  $('#dcScanSummary').textContent=state.method?('Leitura concluída por '+state.method+'. Nenhum arquivo foi enviado, alterado ou apagado.'):'O navegador só lê a pasta que você escolher explicitamente.';
  $('#dcReadProgress').style.width=state.files.length?'100%':'0%';$('#dcResult').hidden=!state.rootName;
 }
 async function scanHandle(handle){
  reset();state.rootName=handle.name;state.method='File System Access API';render();
  const stack=[{h:handle,p:''}];let count=0;
  while(stack.length&&count<8000){const cur=stack.pop();for await(const entry of cur.h.values()){
   const path=cur.p?cur.p+'/'+entry.name:entry.name;
   if(entry.kind==='directory'){state.dirs.push(path);if(stack.length+count<8000)stack.push({h:entry,p:path})}
   else if(entry.kind==='file'){const f=await entry.getFile();state.files.push({name:entry.name,path,size:f.size});state.totalBytes+=f.size;count++}
   if(count>=8000)break;
  }}
  classify();render();
 }
 function scanInput(files){
  reset();const list=[...files];if(!list.length)return;
  const first=list[0].webkitRelativePath||list[0].name;state.rootName=first.split('/')[0];state.method='seletor de pasta do navegador';
  for(const f of list){const path=f.webkitRelativePath||f.name,parts=path.split('/');if(parts.length>2)state.dirs.push(parts.slice(1,-1).join('/'));state.files.push({name:f.name,path,size:f.size});state.totalBytes+=f.size}
  state.dirs=[...new Set(state.dirs.map(x=>x.split('/')[0]))];classify();render();
 }
 $('#dcChooseFolder').addEventListener('click',async()=>{if(window.showDirectoryPicker){try{const h=await window.showDirectoryPicker({mode:'read'});await scanHandle(h)}catch(e){if(e.name!=='AbortError')$('#dcScanSummary').textContent='Não foi possível ler a pasta: '+e.message}}else $('#dcFolderInput').click()});
 $('#dcFolderInput').addEventListener('change',e=>{scanInput(e.target.files);e.target.value=''});
 $('#dcClear').addEventListener('click',()=>{reset();render()});render();
})();
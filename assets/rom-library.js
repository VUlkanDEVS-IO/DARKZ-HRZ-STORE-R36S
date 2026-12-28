/* DARKZ CHANNEL / BUILD 014 */
(()=>{
"use strict";
const $=s=>document.querySelector(s),esc=s=>String(s??"").replace(/[&<>"']/g,c=>({"&":"&amp;","<":"&lt;",">":"&gt;",'"':"&quot;","'":"&#39;"}[c]));
let entries=[],shown=24,filter="all",query="",deviceOnline=false;
const DARKZ_ROM_API="https://darkz-hrz-store-auth.enzolas140.workers.dev";
const sourceCards=$("#romSourceCards"),grid=$("#romGameGrid"),search=$("#romSearch"),more=$("#romLoadMore");
const bytes=n=>{n=Number(n)||0;if(n<1024)return n+" B";if(n<1048576)return(n/1024).toFixed(1)+" KB";if(n<1073741824)return(n/1048576).toFixed(1)+" MB";return(n/1073741824).toFixed(2)+" GB"};
function render(){
 const list=entries.filter(x=>(filter==="all"||x.system===filter)&&(!query||(x.title+" "+x.system+" "+x.name).toLowerCase().includes(query))),page=list.slice(0,shown);
 if(!page.length)grid.innerHTML='<div class="rom-empty-state">No games match your search.</div>';
 else grid.innerHTML=page.map(x=>{
 const url=x.cover_url||"",img=url?'<img loading="lazy" decoding="async" referrerpolicy="no-referrer" src="'+esc(url)+'" alt="Capa de '+esc(x.title)+'" onerror="this.style.display=\'none\';this.nextElementSibling.style.display=\'grid\'">':'',fallback=url?'style="display:none"':'style="display:grid"';
 const btn=deviceOnline?'<button class="rom-download-btn is-install" type="button" data-rom-install="'+esc(x.system)+'" data-rom-id="'+esc(x.id)+'"><span class="rom-action-icon">▣</span><span>INSTALL ON R36S</span></button>':'<a class="rom-download-btn" href="'+esc(x.download_url)+'"><span class="rom-action-icon">▣</span><span>DOWNLOAD ROM</span></a>';
 return '<article class="rom-game-card"><div class="rom-game-cover">'+img+'<div class="rom-cover-fallback" '+fallback+'><span>'+esc(x.system)+' / BOX ART</span><b>'+esc(x.title)+'</b></div></div><div class="rom-game-meta"><b>'+esc(x.title)+'</b><small>'+esc(x.system)+' · '+bytes(x.size)+' · '+esc(x.format||"ROM")+'</small>'+btn+'</div></article>';
 }).join("");
 $("#romResults").textContent=page.length+" DE "+list.length+" GAMES";if(more)more.hidden=page.length>=list.length;
}
async function refreshDevice(){deviceOnline=false;render()}
async function load(){
 try{
 const [r,cr]=await Promise.all([fetch(DARKZ_ROM_API+"/api/roms/catalog",{cache:"no-store"}),fetch("assets/rom-covers.json?v=014",{cache:"no-store"})]);
 if(!r.ok)throw new Error("HTTP "+r.status);
 const data=await r.json(),sources=data.sources||[],covers=cr.ok?((await cr.json()).covers||{}):{};
 if(sourceCards)sourceCards.innerHTML=sources.map(s=>'<article class="rom-source-card"><div class="rom-source-mark">'+esc(s.system)+'</div><div class="rom-source-copy"><b>'+esc(s.label)+'</b><small>'+Number(s.file_count||0)+' games · '+bytes(s.total_size)+' · personal collection</small><em>DARKZ LIBRARY</em></div></article>').join("");
 entries=sources.flatMap(s=>(s.files||[]).map(f=>({...f,system:s.system,cover_url:(covers[s.system+"|"+f.name]||{}).url||"",download_url:(f.download_url?(f.download_url.startsWith("http")?f.download_url:DARKZ_ROM_API+f.download_url):(DARKZ_ROM_API+"/api/roms/r36s-download/"+String(s.system).toLowerCase()+"/"+f.id))})));
 $("#romTotalCount").textContent=String(entries.length);$("#romArchiveState").textContent="COLLECTION AVAILABLE";render();
 }catch(e){$("#romArchiveState").textContent="SOURCE UNAVAILABLE";grid.innerHTML='<div class="rom-empty-state">Failed to load: '+esc(e.message)+'</div>'}
}
document.addEventListener("click",async ev=>{
 const download=ev.target.closest(".rom-download-btn[href]");
 if(download&&window.DARKZ_PROFILE_EVENT){const card=download.closest(".rom-game-card"),title=card?.querySelector(".rom-game-meta>b")?.textContent||download.href;window.DARKZ_PROFILE_EVENT("rom_downloaded",title)}
 const b=ev.target.closest("[data-rom-install]");if(!b)return;ev.preventDefault();if(b.disabled)return;
 b.disabled=true;b.innerHTML="<span>SENDING...</span>";
 try{const r=await fetch("/api/roms/install/"+encodeURIComponent(b.dataset.romInstall)+"/"+encodeURIComponent(b.dataset.romId),{method:"POST"}),x=await r.json();if(!r.ok)throw new Error(x.detail||"Falha ao enviar para o R36S.");b.innerHTML="<span class='rom-action-icon'>✓</span><span>NA FILA DO R36S</span>";b.title="The R36S will install the game and its artwork."}
 catch(e){b.disabled=false;b.innerHTML="<span class='rom-action-icon'>▣</span><span>INSTALL ON R36S</span>";b.title=e.message;alert(e.message)}
});
search?.addEventListener("input",()=>{query=search.value.trim().toLowerCase();shown=24;render()});
document.querySelectorAll("[data-rom-filter]").forEach(b=>b.addEventListener("click",()=>{filter=b.dataset.romFilter;shown=24;document.querySelectorAll("[data-rom-filter]").forEach(x=>x.classList.toggle("active",x===b));render()}));
more?.addEventListener("click",()=>{shown+=24;render()});
async function portsArchive(){const msg=$("#portsArchiveMessage"),state=document.querySelector(".ports-archive-state");if(msg)msg.textContent="Direct installation on R36S is handled by the native app.";if(state)state.textContent="NATIVE APP"}
load();refreshDevice();portsArchive();
})();
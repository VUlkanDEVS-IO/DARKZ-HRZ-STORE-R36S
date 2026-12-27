/* DARKZ CHANNEL / Retro Horizon mirror — checked 26 Dec 2026 */
(()=>{
 "use strict";
 const catalogueUrl="https://jashyoyo94-del.github.io/retro-horizon-ports-/";
 const discordChannel="https://discord.com/channels/1509835343493333082/1561998307000193146";
 const discordInvite="https://discord.gg/sFnVPsZaAM";
 const E=[];
 function add(id,name,genre,platform,status,description,image,warning){
  E.push({id,name,genre,platform,status,description,image:image||"",warning:warning||"",origin:status==="working"?"RETRO HORIZON TEAM LIST":status==="community"?"COMMUNITY DIRECTORY":"RETRO HORIZON ROADMAP"});
 }
 const art={
  "Ice Scream 1":"https://granny1.io/data/image/Ice-Scream-1-Scary-Horror.png",
  "Ice Scream 2":"https://media.plix.gg/flash/game-thumbs/ice-scream-horror-neighborhood-2/960.webp",
  "Ice Scream 3":"https://androidik.net/uploads/posts/2020-03/5e79392304ef5_1.jpg",
  "Ice Scream 4":"https://cdn-bgp.bluestacks.com/BGP/id/gametiles_com.keplerians.icescream4.jpg",
  "Ice Scream 5":"https://i.ytimg.com/vi/pdeePI5tVo0/maxresdefault.jpg",
  "Ice Scream 6":"https://i.ytimg.com/vi/0KeLdNzKIek/maxresdefault.jpg",
  "Ice Scream 7":"https://dl.memuplay.com/new_market/img/com.keplerians.icescreamseven.icon.2022-12-18-10-17-39.png",
  "Ice Scream 8":"https://img2.tapimg.net/post/images/7284cd30849a27cbf6f82fd443c4312f.png",
  "Evil Nun 1":"https://cdn.mobygames.com/8b9a04b2-96ab-11ee-b93a-02420a00018c.webp",
  "Evil Nun 2":"https://games.lol/wp-content/uploads/2023/05/evil-nun-2-pc-full-version.jpg",
  "Mr. Meat 1":"https://games.lol/wp-content/uploads/2021/11/mr-meat-horror-pc-full-version.jpg",
  "Mr. Meat 2":"https://cdn.devuego.es/portadas/mr-meat-2-prison-break.jpg",
  "Kamala":"https://images.gamegator.net/co863t",
  "Soul Knight":"https://rs.0.gaoshouyou.com/i/aa/fc/98aad219d1fcca0c8fefac81ef5eb3b9.jpg",
  "Among Us":"https://shared.cloudflare.steamstatic.com/store_item_assets/steam/apps/945360/library_600x900.jpg",
  "Red Ball 4":"https://spacewaves-2.io/data/image/game/red-ball-4/red-ball-4.jpg",
  "Red Ball 5":"https://media.plix.gg/flash/game-thumbs/red-ball-5/960.webp",
  "GTA IV":"https://media.gtanet.com/images/5501-gta-iv-pc-boxart.jpg",
  "GTA Vice City Android":"https://media.moddb.com/images/games/1/1/65/gta_Vice-city-cover.jpg",
  "Brawl Stars":"https://img.skich.io/games/icons/a75907fc-a105-40b2-9293-f773efd2f210.jpg",
  "Command & Conquer: Generals":"https://a.allegroimg.com/original/1163cb/a13f138540619ff636556c8978e2/Command-Conquer-Generals-PC-BOX-wersja-pudelkowa-gra-strategiczna",
  "Rhythm Heaven Fever":"https://cdn11.bigcommerce.com/s-kzjsut/images/stencil/1280x1280/products/3243/24477/pa.210723.1__56912.1690231632.jpg",
  "Los Angeles Crimes":"https://m.media-amazon.com/images/M/MV5BY2EyMzM2MTctZDFjZC00ZTgxLWFjZDEtNDQ4ODRkZWRjYzUwXkEyXkFqcGc%40._V1_FMjpg_UX1000_.jpg",
  "Angelo and Deemon":"https://images.stopgame.ru/games/logos/25140/angelo_and_deemon_one_hell_of_a_quest-square.jpg",
  "Indian Bikes Driving 3D":"https://play-lh.googleusercontent.com/4GNlArCPZa_V_xF_A_LJ_AckFOJheAv-sOonWF3m2YXGcsiAbjnEe8ALX93h9EALRD0aeUknYGCHzqwzZoqhjG0=w240-h480",
  "Minecraft: Story Mode":"https://products.eneba.games/resized-products/qbuzkwbj8kskaphzcfsr_350x200_2x-0.jpg",
  "Talking Tom Family":"https://media.pocketgamer.biz/images/105446/73671/my-talking-tom-friends-art_s470.jpg",
  "Fruit Ninja":"https://is1-ssl.mzstatic.com/image/thumb/PurpleSource211/v4/bb/1f/88/bb1f88a4-1e36-5141-a8a7-4e4f29acb937/Placeholder.mill/1024x1024wd.png",
  "Temple Run":"https://run3-online.io/data/image/game/temple-run/temple-run.png",
  "CarX Street":"https://is1-ssl.mzstatic.com/image/thumb/Purple221/v4/de/bf/75/debf75f0-006e-8a62-981b-4c3a5b93d6c0/AppIcon-0-0-1x_U007emarketing-0-8-0-85-220.png/1920x1080ia-80.png",
  "Diablo 2":"https://cdn.mobygames.com/covers/9612638-diablo-ii-windows-front-cover.jpg",
  "Shadow Fight 3":"https://cdn-www.bluestacks.com/bs-images/featured_com.nekki.shadowfight3.jpg",
  "Shadow Fight":"https://cdn.mobygames.com/covers/9679896-shadow-fight-2-android-front-cover.png",
  "Modern Combat 2":"https://mkt-web.gameloft.com/static/b23985a6e4482ed11b901fb96fccc339.jpg",
  "Modern Combat 5":"https://images.blacknut.com/60224eff0457c021c5350640.jpg",
  "Bottle Flip":"https://is3-ssl.mzstatic.com/image/thumb/Purple111/v4/b7/ef/bf/b7efbf78-12c1-ca12-a5f1-3d0a7e8bcae2/source/512x512bb.jpg",
  "Super Mario Sunshine":"https://www.powerupgaming.ca/cdn/shop/products/15327_front.jpg",
  "Super Mario Wonderland":"https://pbs.twimg.com/media/GE6KimMXIAATAMz.png",
  "Discord Client":"https://www.gaahleri.com/cdn/shop/files/gaahleri_discord.png",
  "Leo's Fortune":"https://gamespirit.org/image/leo%E2%80%99s-fortune/preload_mnl29_obloghka_leosfortune.jpg",
  "Iron Man":"https://down-vn.img.susercontent.com/file/sg-11134201-23010-lfat2fnooumv2b",
  "Hulk":"https://static.gamesmen.com.au/media/catalog/product/cache/57ddbad6affa8d28869fa47188b75842/x/b/xb3-incredible-hulk-new.jpg",
  "Slender":"https://media.plix.gg/flash/game-thumbs/slender-the-eight-pages/960.webp",
  "Cut the Rope":"https://fastly.mwm-storage.mwmcdn.com/raw_files/52f499ea-c30e-4d39-b874-ac7633b6f29a",
  "Spider Fighter 3":"https://images.forfun.com/v2/fetch/4a/4af41a8249782723eca0760e4de51ad7.png",
  "Real Racing 1":"https://images.igdb.com/igdb/image/upload/t_cover_big_2x/co61n4.jpg"
 };
 // HRZ catalogue main "team" list: entries explicitly labelled working.
 [
  ["Ice Scream 1","Horror","Android"],["Ice Scream 2","Horror","Android"],
  ["Ice Scream 3","Horror","Android"],["Ice Scream 4","Horror","Android"],
  ["Ice Scream 5","Horror","Android"],["Ice Scream 6","Horror","Android"],
  ["Ice Scream 7","Horror","Android"],["Ice Scream 8","Horror","Android"],
  ["Evil Nun 1","Horror","Android"],["Evil Nun 2","Horror","Android"],
  ["Mr. Meat 1","Horror","Android"],["Mr. Meat 2","Horror","Android"],
  ["Kamala","Horror","Android"],["Soul Knight","Action / RPG","Android"],
  ["Among Us","Party / Social","Multi-platform"],["Red Ball 4","Platformer","Android"],
  ["Red Ball 5","Platformer","As listed by team"],["Level Devil","Platformer","Android / Web"],
  ["GTA IV","Open-world action","PC"],["GTA Vice City Android","Open-world action","Android"]
 ].forEach(x=>add("rh-working-"+x[0].toLowerCase().replace(/[^a-z0-9]+/g,"-"),x[0],x[1],x[2],"working",x[0]==="GTA Vice City Android"?"O catálogo lista como working; o anúncio de roadmap de 21/12/2026 informa que o port já havia sido lançado.":"Listado como working na seção de projetos da equipe Retro Horizon.",art[x[0]],x[0]==="Red Ball 5"?"O próprio catálogo também repete Red Ball 5 na lista Future. O estado aparece com ressalva.":""));
 // Announced in the pasted Discord roadmap.
 [
  ["GTA III Android","Open-world action","Android","Anunciado para o marco de 1.000 membros."],
  ["Goat Simulator","Simulation / Action","Linux handhelds","Anunciado para o marco de 2.000 membros."],
  ["GTA Vice City Stories PSP","Open-world action","PSP / R36S roadmap","Anunciado para o marco de 2.500 membros."]
 ].forEach(x=>add("rh-announced-"+x[0].toLowerCase().replace(/[^a-z0-9]+/g,"-"),x[0],x[1],x[2],"upcoming",x[3]+" É roadmap: ainda não é um download confirmado.",art[x[0]]));
 [
  ["Brawl Stars","Action / Multiplayer","Mobile"],["Overpeek","Action","TBC"],
  ["Command & Conquer: Generals","Strategy","PC"],["Rhythm Heaven Fever","Rhythm","Wii"],
  ["Los Angeles Crimes","Sandbox / Action","Android"],["Angelo and Deemon","Adventure","PC / Mobile"]
 ].forEach(x=>add("rh-upcoming-"+x[0].toLowerCase().replace(/[^a-z0-9]+/g,"-"),x[0],x[1],x[2],"upcoming","Listado pelo catálogo público em Upcoming; ainda sem link de download.",art[x[0]]));
 [
  ["Baldi's Basics 2","Horror","TBC"],["Indian Bikes Driving 3D","Driving","Android"],
  ["Minecraft: Story Mode","Adventure","Multi-platform"],["Talking Tom Family","Casual","Mobile"],
  ["Dead Cells","Action / Roguelite","Multi-platform"],["Hades","Action / Roguelike","PC / Console"],
  ["Fruit Ninja","Arcade","Mobile"],["Temple Run","Endless runner","Mobile"],
  ["1FPS Strike","Shooter","TBC"],["CarX Street","Racing","Mobile / PC"],
  ["GTA 5 Legacy","Open-world action","PC"],["Gorilla Attack Park","Action","TBC"]
 ].forEach(x=>add("rh-future-"+x[0].toLowerCase().replace(/[^a-z0-9]+/g,"-"),x[0],x[1],x[2],"future","Ideia/listagem Future do catálogo. Não é anúncio de lançamento nem port disponível.",art[x[0]]));
 // Community directory. These are not promoted as HRZ-developed or verified working ports.
 [
  ["Diablo 2","Action / RPG"],["Shadow Fight 3","Action / RPG"],["Shadow Fight","Action / RPG"],
  ["Modern Combat 2","Action"],["Modern Combat 5","Action"],["Bottle Flip","Arcade"],
  ["GTA IV: San Andreas Mod","Open-world action"],["Super Mario Sunshine","Platformer"],
  ["Super Mario Wonderland","Platformer"],["GTA United","Open-world action"],
  ["Discord Client","Utility"],["Leo's Fortune","Platformer"],["Iron Man","Action"],["Hulk","Action"],
  ["Payback","Action"],["Slender","Horror"],["Cut the Rope","Puzzle"],
  ["Minecraft Dungeons","Action / RPG"],["Spider Fighter 3","Action / RPG"],["Real Racing 1","Racing"]
 ].forEach(x=>add("rh-community-"+x[0].toLowerCase().replace(/[^a-z0-9]+/g,"-"),x[0],x[1],"Various / not specified","community","Listagem comunitária. O catálogo não atribui crédito de desenvolvimento nem confirma disponibilidade.",art[x[0]],x[0]==="GTA IV: San Andreas Mod"?"Não é confirmação de um port oficial de GTA San Andreas para R36S.":""));
 const esc=s=>String(s||"").replace(/[&<>"']/g,c=>({"&":"&amp;","<":"&lt;",">":"&gt;",'"':"&quot;","'":"&#39;"}[c]));
 const labels={working:"TEAM LISTED · WORKING",upcoming:"UPCOMING",future:"FUTURE IDEA",community:"COMMUNITY LISTED"};
 const counts={working:E.filter(x=>x.status==="working").length,upcoming:E.filter(x=>x.status==="upcoming").length,future:E.filter(x=>x.status==="future").length,community:E.filter(x=>x.status==="community").length};
 const all=document.getElementById("rh-grid");
 if(!all)return;
 document.getElementById("rh-count-total").textContent=String(E.length);
 document.getElementById("rh-count-working").textContent=String(counts.working);
 document.getElementById("rh-count-roadmap").textContent=String(counts.upcoming+counts.future);
 document.getElementById("rh-count-community").textContent=String(counts.community);
 const state={filter:"all",query:""};
 function card(x){
  const image=x.image?'<img loading="lazy" decoding="async" referrerpolicy="no-referrer" src="'+esc(x.image)+'" alt="" onerror="this.remove()">':"";
  const warning=x.warning?'<div class="rh-warning">'+esc(x.warning)+'</div>':"";
  const pkg=(window.DARKZ_HRZ_PACKAGE_INDEX||{})[x.id]||null;
  const ready=!!(pkg&&pkg.url);
  const zip=ready
   ?'<a class="rh-download-link" href="'+esc(pkg.url)+'" target="_blank" rel="noopener">DOWNLOAD ZIP ↗</a>'
   :'<span class="rh-zip-status '+(x.status==="working"?"pending":"unreleased")+'">'+(x.status==="working"?"ZIP SLOT / BUCKET PENDING":"NO RELEASE ZIP")+'</span>';
  const source=x.status==="working"?catalogueUrl:discordChannel;
  return '<article class="rh-card" data-port-id="'+esc(x.id)+'"><div class="rh-cover">'+image+'<div class="rh-cover-copy"><b>'+esc(x.name)+'</b><small>'+esc(x.genre)+'</small></div></div><div class="rh-card-body"><div class="rh-card-top"><h3>'+esc(x.name)+'</h3><span class="rh-state '+x.status+'">'+labels[x.status]+'</span></div><div class="rh-meta">'+esc(x.platform)+'</div><p class="rh-description">'+esc(x.description)+'</p>'+warning+'<div class="rh-card-foot"><span class="rh-origin">'+esc(x.origin)+'</span><div class="rh-card-actions">'+zip+'<a href="'+source+'" target="_blank" rel="noopener">SOURCE ↗</a></div></div></div></article>';
 }
 function render(){
  const list=E.filter(x=>(state.filter==="all"||x.status===state.filter)&&(!state.query||[x.name,x.genre,x.platform,x.description,x.status].join(" ").toLowerCase().includes(state.query)));
  all.innerHTML=list.length?list.map(card).join(""):'<div class="rh-empty">Nenhum port encontrado neste filtro.</div>';
  document.getElementById("rh-results").textContent=list.length+" DE "+E.length+" ENTRADAS";
  document.querySelectorAll("[data-rh-filter]").forEach(b=>b.classList.toggle("active",b.dataset.rhFilter===state.filter));
 }
 document.getElementById("rh-search").addEventListener("input",e=>{state.query=e.target.value.trim().toLowerCase();render();});
 document.querySelectorAll("[data-rh-filter]").forEach(b=>b.addEventListener("click",()=>{state.filter=b.dataset.rhFilter;render();}));
 render();
 fetch("assets/ports-packages.json",{cache:"no-store"}).then(r=>{if(!r.ok)throw Error("No package index");return r.json();}).then(data=>{window.DARKZ_HRZ_PACKAGE_INDEX=data.packages||{};render();}).catch(()=>{window.DARKZ_HRZ_PACKAGE_INDEX={};});
})();

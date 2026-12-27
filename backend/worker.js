const C={"Access-Control-Allow-Origin":"*","Access-Control-Allow-Headers":"Authorization,Content-Type","Access-Control-Allow-Methods":"GET,POST,OPTIONS","Cache-Control":"no-store"};
const J=(x,s=200)=>new Response(JSON.stringify(x),{status:s,headers:{...C,"Content-Type":"application/json"}});
const E=new TextEncoder(),B=b=>btoa(String.fromCharCode(...new Uint8Array(b))).replace(/=/g,"").replace(/\+/g,"-").replace(/\//g,"_"),U=s=>Uint8Array.from(atob(s.replace(/-/g,"+").replace(/_/g,"/")+"=".repeat((4-s.length%4)%4)),c=>c.charCodeAt(0)),R=n=>{let b=new Uint8Array(n);crypto.getRandomValues(b);return b};
const H=async s=>B(await crypto.subtle.digest("SHA-256",E.encode(s))),P=async(p,s)=>{let k=await crypto.subtle.importKey("raw",E.encode(p),"PBKDF2",false,["deriveBits"]);return B(await crypto.subtle.deriveBits({name:"PBKDF2",salt:s,iterations:100000,hash:"SHA-256"},k,256))};
const PUB=u=>({id:u.id,username:u.username,dark_points:u.dark_points,xp:u.xp,level:u.level,created_at:u.created_at});
async function auth(r,e){let t=(r.headers.get("Authorization")||"").replace(/^Bearer\s+/i,"");if(!t)return null;let th=await H(t),u=await e.DB.prepare("SELECT u.* FROM sessions s JOIN users u ON u.id=s.user_id WHERE s.token_hash=? AND s.expires_at>?").bind(th,Math.floor(Date.now()/1000)).first();return u?{u,th}:null}
async function issue(e,id){let t=B(R(32)),n=Math.floor(Date.now()/1000);await e.DB.prepare("INSERT INTO sessions(token_hash,user_id,expires_at,created_at) VALUES(?,?,?,?)").bind(await H(t),id,n+2592000,n).run();return t}

const DARKZ_PUBLIC_ROM_CATALOG_V1 = true;
const DARKZ_ROM_SOURCES = {
  "gba-collection": { system:"GBA", label:"Game Boy Advance", allowed:new Set([".zip",".gba"]), details_url:"https://archive.org/details/gba-collection" },
  "ps1-roms": { system:"PS1", label:"PlayStation", allowed:new Set([".chd",".cue",".bin",".iso",".pbp"]), details_url:"https://archive.org/details/ps1-roms" }
};
const DARKZ_ROM_CACHE_KEY = new Request("https://darkz-hrz-store-auth.enzolas140.workers.dev/__internal/darkz-rom-catalog-v1");
async function darkzRomCatalog(){
  const cache = caches.default;
  const cached = await cache.match(DARKZ_ROM_CACHE_KEY);
  if (cached) return new Response(cached.body,{status:200,headers:{...C,"Content-Type":"application/json","Cache-Control":"public, max-age=600","X-DARKZ-Catalog":"HIT"}});
  try {
    const sources = [];
    for (const [identifier,spec] of Object.entries(DARKZ_ROM_SOURCES)) {
      const response = await fetch("https://archive.org/metadata/"+encodeURIComponent(identifier),{headers:{"User-Agent":"DARKZ-HRZ-STORE/1.0 (public catalogue metadata)"}});
      if (!response.ok) throw new Error("Public metadata source returned HTTP "+response.status);
      const payload = await response.json();
      const metadata = payload.metadata || {};
      const files = [];
      for (const entry of (payload.files || [])) {
        const name = String(entry.name || "");
        const ext = (name.match(/\.[^.]+$/) || [""])[0].toLowerCase();
        if (!name || name.includes("/") || name.includes("\\") || !spec.allowed.has(ext)) continue;
        const id = B(E.encode(name));
        files.push({
          id, name, title:name.slice(0,-ext.length), system:spec.system,
          size:Number(entry.size || 0), sha1:String(entry.sha1 || ""), md5:String(entry.md5 || ""),
          format:String(entry.format || ext.slice(1).toUpperCase()),
          download_url:"/api/roms/r36s-download/"+spec.system.toLowerCase()+"/"+id
        });
      }
      sources.push({
        identifier, system:spec.system, label:spec.label, title:String(metadata.title || identifier),
        details_url:spec.details_url, file_count:files.length,
        total_size:files.reduce((sum,item)=>sum+item.size,0),
        license_url:metadata.licenseurl || null, rights:metadata.rights || null,
        availability:"available", files
      });
    }
    const result = new Response(JSON.stringify({sources,registered_records:[],catalogue_only:true}),{
      status:200,headers:{...C,"Content-Type":"application/json","Cache-Control":"public, max-age=600","X-DARKZ-Catalog":"MISS"}
    });
    await cache.put(DARKZ_ROM_CACHE_KEY,result.clone());
    return result;
  } catch (error) {
    return J({error:"Catálogo DARKZ indisponível.",detail:String(error).slice(0,180)},502);
  }
}

async function acceptedFriend(env, userId, username) {
  const name = String(username || "").trim();
  if (!/^[A-Za-z0-9_]{3,20}$/.test(name)) return null;
  return await env.DB.prepare(
    "SELECT u.id,u.username FROM users u " +
    "JOIN friends f1 ON f1.friend_id=u.id AND f1.user_id=? AND f1.status='accepted' " +
    "JOIN friends f2 ON f2.user_id=u.id AND f2.friend_id=? AND f2.status='accepted' " +
    "WHERE u.username=? COLLATE NOCASE"
  ).bind(userId,userId,name).first();
}
async function chatMessages(env, userId, friendId, after, latest) {
  const sql = "SELECT m.id,s.username sender,r.username receiver,m.body,m.created_at " +
    "FROM messages m JOIN users s ON s.id=m.sender_id JOIN users r ON r.id=m.receiver_id " +
    "WHERE ((m.sender_id=? AND m.receiver_id=?) OR (m.sender_id=? AND m.receiver_id=?)) " +
    (latest ? "ORDER BY m.id DESC LIMIT 50" : "AND m.id>? ORDER BY m.id ASC LIMIT 50");
  const stmt = latest
    ? env.DB.prepare(sql).bind(userId,friendId,friendId,userId)
    : env.DB.prepare(sql).bind(userId,friendId,friendId,userId,after);
  const result = await stmt.all();
  const messages = result.results || [];
  if (latest) messages.reverse();
  return messages;
}
async function darkzRomDownload(system,id){
  const response = await darkzRomCatalog();
  if (!response.ok) return response;
  const catalog = await response.json();
  const source = (catalog.sources || []).find(item=>String(item.system||"").toLowerCase()===system.toLowerCase());
  const file = source && (source.files || []).find(item=>item.id===id);
  if (!source || !file) return J({error:"Arquivo não encontrado no catálogo DARKZ."},404);
  const target = "https://archive.org/download/"+encodeURIComponent(source.identifier)+"/"+encodeURIComponent(file.name)+"?download=1";
  return new Response(null,{status:302,headers:{...C,"Location":target,"Cache-Control":"no-store"}});
}

export default{async fetch(r,e){
if(r.method==="OPTIONS")return new Response(null,{status:204,headers:C});
let p=new URL(r.url).pathname;
try{
if(p==="/api/roms/catalog"&&r.method==="GET")return await darkzRomCatalog();
const darkzRomMatch=p.match(/^\/api\/roms\/(?:r36s-)?download\/(gba|ps1)\/([^/]+)$/i);
if(darkzRomMatch&&r.method==="GET")return await darkzRomDownload(darkzRomMatch[1],darkzRomMatch[2]);

if(p==="/"||p==="/health"||p==="/api/health")return J({ok:true,service:"DARKZ HRZ STORE AUTH",database:"connected"});
if(p==="/api/auth/register"&&r.method==="POST"){let b=await r.json(),n=String(b.username||"").trim(),pw=String(b.password||"");if(!/^[A-Za-z0-9_]{3,20}$/.test(n))return J({error:"Nome: 3–20 caracteres, letras, números ou _."},400);if(pw.length<8||pw.length>128)return J({error:"A senha precisa ter pelo menos 8 caracteres."},400);let s=R(16),id=crypto.randomUUID(),now=Math.floor(Date.now()/1000);try{await e.DB.prepare("INSERT INTO users(id,username,password_salt,password_hash,created_at,updated_at,dark_points,xp,level) VALUES(?,?,?,?,?,?,0,0,1)").bind(id,n,B(s),await P(pw,s),now,now).run()}catch(x){if(String(x).includes("UNIQUE"))return J({error:"Nome de usuário já existe."},409);throw x}let token=await issue(e,id),u={id,username:n,dark_points:0,xp:0,level:1,created_at:now};return J({ok:true,token,user:PUB(u)},201)}
if(p==="/api/auth/login"&&r.method==="POST"){let b=await r.json(),u=await e.DB.prepare("SELECT * FROM users WHERE username=? COLLATE NOCASE").bind(String(b.username||"").trim()).first();if(!u||await P(String(b.password||""),U(u.password_salt))!==u.password_hash)return J({error:"Usuário ou senha incorretos."},401);return J({ok:true,token:await issue(e,u.id),user:PUB(u)})}
let a=await auth(r,e);
if(p==="/api/auth/me"&&r.method==="GET")return a?J({authenticated:true,user:PUB(a.u)}):J({authenticated:false},401);
if(p==="/api/auth/logout"&&r.method==="POST"){if(a)await e.DB.prepare("DELETE FROM sessions WHERE token_hash=?").bind(a.th).run();return J({ok:true})}
if(p==="/api/profile"&&r.method==="GET"){if(!a)return J({error:"Faça login."},401);let x=await e.DB.prepare("SELECT event_type,COUNT(*) total FROM events WHERE user_id=? GROUP BY event_type").bind(a.u.id).all();return J({user:PUB(a.u),events:x.results||[]})}
if(p==="/api/profile/event"&&r.method==="POST"){if(!a)return J({error:"Faça login."},401);let b=await r.json(),v={favorite_added:5,game_added:10,rom_downloaded:15,rom_installed:20,device_connected:50,port_opened:2},t=String(b.type||""),ref=String(b.ref||t).slice(0,120);if(!(t in v))return J({error:"Evento inválido."},400);let now=Math.floor(Date.now()/1000),x=v[t],ins=await e.DB.prepare("INSERT OR IGNORE INTO events(user_id,event_type,event_ref,created_at) VALUES(?,?,?,?)").bind(a.u.id,t,ref,now).run();if(ins.meta?.changes)await e.DB.prepare("UPDATE users SET xp=xp+?,dark_points=dark_points+?,level=1+CAST((xp+?)/250 AS INTEGER),updated_at=? WHERE id=?").bind(x,Math.max(1,Math.floor(x/5)),x,now,a.u.id).run();let u=await e.DB.prepare("SELECT * FROM users WHERE id=?").bind(a.u.id).first();return J({ok:true,user:PUB(u)})}
if(p==="/api/friends"&&r.method==="GET"){if(!a)return J({error:"Faça login."},401);let x=await e.DB.prepare("SELECT u.username,f.status FROM friends f JOIN users u ON u.id=f.friend_id WHERE f.user_id=? AND f.status='accepted' AND EXISTS(SELECT 1 FROM friends r WHERE r.user_id=u.id AND r.friend_id=f.user_id AND r.status='accepted') ORDER BY u.username COLLATE NOCASE").bind(a.u.id).all();return J({friends:x.results||[]})}
if(p==="/api/friends/add"&&r.method==="POST"){if(!a)return J({error:"Faça login."},401);let b=await r.json(),f=await e.DB.prepare("SELECT id FROM users WHERE username=? COLLATE NOCASE").bind(String(b.username||"").trim()).first();if(!f)return J({error:"Usuário não encontrado."},404);if(f.id===a.u.id)return J({error:"Você não pode se adicionar."},400);let n=Math.floor(Date.now()/1000);await e.DB.prepare("INSERT OR IGNORE INTO friends(user_id,friend_id,status,created_at) VALUES(?,?,'accepted',?)").bind(a.u.id,f.id,n).run();await e.DB.prepare("INSERT OR IGNORE INTO friends(user_id,friend_id,status,created_at) VALUES(?,?, 'accepted',?)").bind(f.id,a.u.id,n).run();return J({ok:true})}

if(p==="/api/chat/messages"&&r.method==="GET"){
  if(!a)return J({error:"Faça login."},401);
  const url=new URL(r.url),username=String(url.searchParams.get("with")||"").trim();
  const afterRaw=url.searchParams.get("after")||"0",after=Number(afterRaw);
  if(!Number.isSafeInteger(after)||after<0)return J({error:"Cursor inválido."},400);
  const friend=await acceptedFriend(e,a.u.id,username);
  if(!friend)return J({error:"Chat disponível apenas entre amigos aceitos."},403);
  const messages=await chatMessages(e,a.u.id,friend.id,after,after===0);
  return J({messages,cursor:messages.length?messages[messages.length-1].id:after,friend:{username:friend.username}});
}
if(p==="/api/chat/messages"&&r.method==="POST"){
  if(!a)return J({error:"Faça login."},401);
  const b=await r.json(),username=String(b.with||"").trim(),body=typeof b.message==="string"?b.message.trim():"";
  if(!body||body.length>500)return J({error:"A mensagem deve ter entre 1 e 500 caracteres."},400);
  const friend=await acceptedFriend(e,a.u.id,username);
  if(!friend)return J({error:"Chat disponível apenas entre amigos aceitos."},403);
  const now=Math.floor(Date.now()/1000);
  const inserted=await e.DB.prepare("INSERT INTO messages(sender_id,receiver_id,body,created_at) VALUES(?,?,?,?)")
    .bind(a.u.id,friend.id,body,now).run();
  const id=inserted.meta?.last_row_id;
  const message=await e.DB.prepare(
    "SELECT m.id,s.username sender,r.username receiver,m.body,m.created_at " +
    "FROM messages m JOIN users s ON s.id=m.sender_id JOIN users r ON r.id=m.receiver_id WHERE m.id=?"
  ).bind(id).first();
  return J({ok:true,message},201);
}
return J({error:"Rota não encontrada."},404);
}catch(x){return J({error:"Erro interno.",detail:String(x).slice(0,160)},500)}
}};
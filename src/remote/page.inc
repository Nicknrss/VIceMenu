// A página do celular, inteira neste arquivo. O texto que vem do menu entra por textContent, nunca como HTML.
constexpr const char* kRemotePage = R"html(<!doctype html><html><head><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<title>VIceMenu</title><style>
*{box-sizing:border-box;-webkit-tap-highlight-color:transparent}
body{margin:0;min-height:100vh;background:linear-gradient(#3a1b52,#150f2b 60%);background-attachment:fixed;color:#fff;font:17px/1.35 system-ui,sans-serif;padding:0 12px 96px}
h1{font-size:15px;margin:0;padding:16px 4px 2px;color:#ff8fc0;letter-spacing:.04em}
h2{font-size:24px;margin:0 4px 12px;color:#ffc27a}
.i{display:flex;align-items:center;gap:8px;min-height:52px;padding:6px 14px;margin:6px 0;border:0;border-radius:12px;background:#2a1d49;color:#fff;width:100%;font:inherit;text-align:left}
.i.on{outline:2px solid #ff5fa2}.i span{flex:1;overflow-wrap:anywhere}.i b{color:#ffc27a;font-weight:600;max-width:45%;overflow-wrap:anywhere;text-align:right}
.h{color:#6fe0ea;font-size:14px;margin:18px 6px 4px}
.i button{width:48px;height:44px;border:0;border-radius:10px;background:#43306d;color:#fff;font-size:20px}
nav{position:fixed;left:0;right:0;bottom:0;display:flex;gap:10px;padding:12px;background:#150f2bf2}
nav button{flex:1;height:54px;border:0;border-radius:12px;background:#ff5fa2;color:#1d0b1c;font:600 20px system-ui}
#off{padding:24px 6px;color:#cbbfe6}
</style></head><body><h1>VIceMenu</h1><h2 id="t"></h2><p id="off" hidden>•••</p><main id="m"></main>
<nav><button id="b">&#8592;</button><button id="o">&#9776;</button></nav><script>
const $=i=>document.getElementById(i),base=location.pathname.replace(/\/$/,'');let last='',s={};
const send=(w,n=0)=>fetch(`${base}/do/${w}/${s.page||0}/${n}`,{method:'POST'}).then(()=>setTimeout(load,120)).catch(()=>{});
$('b').onclick=()=>send('back');$('o').onclick=()=>send('toggle');
async function load(){let t;try{t=await(await fetch(base+'/state')).text()}catch{$('off').hidden=false;return}
$('off').hidden=true;if(t===last)return;const old=s.page;last=t;s=JSON.parse(t);$('t').textContent=s.title||'';
const m=$('m');m.replaceChildren(...(s.items||[]).map((x,n)=>{const i=n+(s.first||0);
if(x.k==='h'){const d=document.createElement('div');d.className='h';d.textContent=x.l;return d}
const d=document.createElement('div');d.className='i'+(i===s.cursor?' on':'');const a=document.createElement('span');a.textContent=x.l;d.append(a);
if(x.v){const b=document.createElement('b');b.textContent=x.v;d.append(b)}
if(x.k==='n'){for(const[g,w]of[['−','less'],['+','more']]){const b=document.createElement('button');b.textContent=g;b.onclick=e=>{e.stopPropagation();send(w,i)};d.append(b)}}
else if(x.k!=='i')d.onclick=()=>send('use',i);return d}));if(old!==s.page)scrollTo(0,0)}
load();setInterval(load,700);
</script></body></html>)html";

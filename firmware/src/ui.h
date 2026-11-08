// Self-contained web UI (no CDN, no external assets). Names are rendered with
// textContent only, never innerHTML, to prevent HTML injection.
#pragma once
static const char UI_HTML[] = R"HTML(<!doctype html><html><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1"><title>Essentials</title>
<style>body{font-family:system-ui,sans-serif;margin:0;padding:12px;max-width:760px}
h1{font-size:1.2em;margin:0 0 6px}#st{font-size:.9em;color:#444}#msg{min-height:1.2em;color:#a00}
table{width:100%;border-collapse:collapse}td{padding:6px 4px;border-bottom:1px solid #ddd;word-break:break-all}
button{padding:6px 10px;margin:2px}a{color:#05c;cursor:pointer}.r{text-align:right;white-space:nowrap}
progress{width:100%}</style></head><body>
<h1>Essentials</h1><div id="st">loading…</div><p id="msg"></p>
<div><b id="cwd">/</b></div>
<div><input type="file" id="f" multiple><button id="up">Upload</button>
<button id="mk">New folder</button><button id="rf">Refresh</button></div>
<progress id="pg" value="0" max="1" hidden></progress>
<table><tbody id="ls"></tbody></table>
<script>
let cwd='/';const $=id=>document.getElementById(id);
const q=s=>encodeURIComponent(s);
const join=(d,n)=>d==='/'?'/'+n:d+'/'+n;
function fmt(b){const u=['B','KB','MB','GB'];let i=0;while(b>=1024&&i<3){b/=1024;i++}return b.toFixed(i?1:0)+' '+u[i]}
function msg(t){$('msg').textContent=t||''}
async function api(u,o){const r=await fetch(u,o);let j={};try{j=await r.json()}catch(e){}
 if(!r.ok)throw new Error(j.error||('HTTP '+r.status));return j}
async function status(){try{const s=await api('/api/status');
 $('st').textContent=s.sd_ok?('Used '+fmt(s.used)+' of '+fmt(s.total)+' · free '+fmt(s.free)+(s.busy?' · BUSY':'')):'SD card not available'}
 catch(e){$('st').textContent='Device not reachable'}}
async function list(){msg('');$('cwd').textContent=cwd;const tb=$('ls');tb.textContent='';
 try{const j=await api('/api/list?path='+q(cwd));
 if(cwd!=='/'){const tr=tb.insertRow();const a=document.createElement('a');a.textContent='⬆ ..';
  a.onclick=()=>{cwd=cwd.slice(0,cwd.lastIndexOf('/'))||'/';list()};tr.insertCell().appendChild(a);tr.insertCell();tr.insertCell()}
 j.entries.sort((a,b)=>(b.dir-a.dir)||a.name.localeCompare(b.name));
 for(const e of j.entries){const tr=tb.insertRow();const p=join(cwd,e.name);const a=document.createElement('a');
  a.textContent=(e.dir?'📁 ':'')+e.name;
  if(e.dir)a.onclick=()=>{cwd=p;list()};else{a.href='/api/download?path='+q(p);a.setAttribute('download',e.name)}
  tr.insertCell().appendChild(a);const c=tr.insertCell();c.className='r';c.textContent=e.dir?'':fmt(e.size);
  const b=document.createElement('button');b.textContent='Delete';b.onclick=()=>del(p,e.dir);const d=tr.insertCell();d.className='r';d.appendChild(b)}
 }catch(e){msg(e.message)}status()}
async function del(p,dir){if(!confirm('Permanently delete '+(dir?'empty folder ':'')+p+' ?'))return;
 try{await api('/api/delete?confirm=yes&path='+q(p),{method:'POST'});list()}catch(e){msg(e.message)}}
$('mk').onclick=async()=>{const n=prompt('Folder name');if(!n)return;
 try{await api('/api/mkdir?path='+q(join(cwd,n)),{method:'POST'});list()}catch(e){msg(e.message)}};
function upOne(file){return new Promise((res,rej)=>{const x=new XMLHttpRequest();const fd=new FormData();fd.append('file',file,file.name);
 x.open('POST','/api/upload?dir='+q(cwd)+'&size='+file.size);
 x.upload.onprogress=e=>{$('pg').value=e.loaded;$('pg').max=e.total||1};
 x.onload=()=>{let j={};try{j=JSON.parse(x.responseText)}catch(e){}x.status==200?res():rej(new Error(file.name+': '+(j.error||x.status)))};
 x.onerror=()=>rej(new Error(file.name+': connection lost'));x.send(fd)})}
$('up').onclick=async()=>{const fs=[...$('f').files];if(!fs.length)return;$('pg').hidden=false;
 for(const f of fs){msg('Uploading '+f.name+'…');try{await upOne(f)}catch(e){msg(e.message);break}}
 $('pg').hidden=true;$('f').value='';list()};
$('rf').onclick=list;list();
</script></body></html>)HTML";

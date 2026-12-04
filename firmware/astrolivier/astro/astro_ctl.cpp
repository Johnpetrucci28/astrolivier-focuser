// -------------------------------------------------------
// AstrOlivier : page de pilotage du focuser pour telephone
// Serveur HTTP sur le port 80 (8080 si le Web Server d'origine est active)
//   /            page de pilotage
//   /api/state   etat JSON
//   /api/move?n=-100          deplacement relatif (impulsions = pas)
//   /api/goto?p=12345         aller a la position cible
//   /api/jog?d=1&ms=2000      mouvement pendant une duree (d=1 sortir, d=-1 rentrer)
//                             (repete toutes les 200 ms par la page tant qu'on maintient le bouton)
//   /api/halt                 arret
//   /api/sync?p=0             definir la position actuelle (sans bouger)
//   /api/speed?sps=400        vitesse en pas/s (20..4000), enregistree (msdelay de la carte)
//   /api/hold?on=1            moteur bloque au repos (coil power)
// -------------------------------------------------------
#include <Arduino.h>
#include <WebServer.h>
#include "config.h"
#include "astro_core.h"

extern char Controller_IP[];
extern bool astro_ctl_websrvr_enabled(void);

static WebServer* ctl = nullptr;
static uint16_t ctl_port = 80;

static const char CTL_PAGE[] PROGMEM = R"rawliteral(<!doctype html>
<html lang="fr"><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1,maximum-scale=1,user-scalable=no">
<meta name="theme-color" content="#0b0e14">
<title>AstrOlivier Focuser</title>
<style>
:root{--bg:#0b0e14;--card:#151a24;--line:#252c3a;--tx:#e8ecf3;--mu:#8a93a6;--ac:#4da3ff;--ok:#3ecf8e;--st:#ff4d5e;--wa:#ffb547}
body.nuit{--bg:#000;--card:#120000;--line:#2a0000;--tx:#ff3b3b;--mu:#a01818;--ac:#ff2a2a;--ok:#ff2a2a;--st:#ff0000;--wa:#ff2a2a}
*{box-sizing:border-box;-webkit-tap-highlight-color:transparent}
body{margin:0;background:var(--bg);color:var(--tx);font:16px/1.35 system-ui,-apple-system,Segoe UI,Roboto,sans-serif;padding:12px 14px 96px;max-width:520px;margin:auto;user-select:none}
header{display:flex;align-items:center;justify-content:space-between;margin:2px 0 10px}
h1{font-size:17px;margin:0;letter-spacing:.3px}h1 b{color:var(--ac)}
.pill{font-size:12px;border:1px solid var(--line);border-radius:99px;padding:4px 10px;color:var(--mu);background:none}
.card{background:var(--card);border:1px solid var(--line);border-radius:16px;padding:14px;margin-bottom:12px}
.pos{text-align:center}
.pos .lab{color:var(--mu);font-size:12px;text-transform:uppercase;letter-spacing:1px}
.pos .big{font:700 56px/1.05 ui-monospace,Consolas,monospace;font-variant-numeric:tabular-nums;margin:2px 0}
.row{display:flex;gap:8px;justify-content:space-between;align-items:center}
.st{display:inline-flex;align-items:center;gap:6px;font-weight:600;font-size:14px}
.dot{width:9px;height:9px;border-radius:50%;background:var(--ok)}
.mv .dot{background:var(--wa);animation:p .8s infinite}@keyframes p{50%{opacity:.25}}
.bar{height:6px;border-radius:9px;background:var(--line);overflow:hidden;margin:10px 0 8px}.bar i{display:block;height:100%;width:0;background:var(--ac);transition:width .25s}
.meta{display:flex;justify-content:space-between;color:var(--mu);font-size:13px}
h2{font-size:13px;margin:0 0 10px;color:var(--mu);text-transform:uppercase;letter-spacing:1px;font-weight:600}
.chips{display:flex;gap:6px;flex-wrap:wrap;margin-bottom:10px}
.chip{flex:1;min-width:52px;padding:9px 0;border-radius:10px;border:1px solid var(--line);background:none;color:var(--tx);font-size:15px}
.chip.on{background:var(--ac);border-color:var(--ac);color:#fff}
body.nuit .chip.on{color:#000}
.two{display:grid;grid-template-columns:1fr 1fr;gap:10px}
.btn{padding:16px 0;border-radius:12px;border:0;font-size:17px;font-weight:600;background:var(--line);color:var(--tx);width:100%}
.btn:active,.btn.hold{filter:brightness(1.5)}
.btn.pri{background:var(--ac);color:#fff}body.nuit .btn.pri{color:#000}
input{width:100%;padding:12px;border-radius:10px;border:1px solid var(--line);background:var(--bg);color:var(--tx);font-size:17px;font-variant-numeric:tabular-nums}
.inl{display:flex;gap:8px;margin-bottom:10px}.inl input{flex:1}.inl .btn{width:auto;padding:0 18px}
.small{color:var(--mu);font-size:12px;margin-top:8px}
input[type=range]{padding:0;border:0;background:none;accent-color:var(--ac)}
.stop{position:fixed;left:14px;right:14px;bottom:14px;max-width:492px;margin:auto;padding:18px;border-radius:16px;border:0;background:var(--st);color:#fff;font-size:20px;font-weight:800;letter-spacing:2px;box-shadow:0 6px 24px rgba(0,0,0,.5)}
body.nuit .stop{color:#000}
.toast{position:fixed;left:50%;bottom:92px;transform:translateX(-50%);background:var(--card);border:1px solid var(--line);padding:8px 14px;border-radius:10px;font-size:14px;opacity:0;transition:opacity .2s;pointer-events:none}
.toast.on{opacity:1}
.off{opacity:.45}
details summary{cursor:pointer;color:var(--mu);font-size:13px;text-transform:uppercase;letter-spacing:1px;font-weight:600;list-style:none}
input[type=range]{-webkit-appearance:none;appearance:none;height:6px;border-radius:9px;background:var(--line);padding:0}
input[type=range]::-webkit-slider-thumb{-webkit-appearance:none;width:24px;height:24px;border-radius:50%;background:var(--ac);border:0}
input[type=range]::-moz-range-thumb{width:24px;height:24px;border-radius:50%;background:var(--ac);border:0}
</style></head><body>
<header><h1>Astr<b>O</b>livier · Focuser</h1><button class="pill" id="nuit">Mode nuit</button></header>

<div class="card pos" id="pc">
 <div class="row"><span class="lab">Position</span><span class="st"><span class="dot"></span><span id="st">…</span></span></div>
 <div class="big" id="p">-----</div>
 <div class="bar"><i id="bar"></i></div>
 <div class="meta"><span>Cible <b id="t">-</b></span><span id="tc">T --.-</span><span>Max <b id="x">-</b></span></div>
</div>

<div class="card">
 <h2>Impulsions (pas)</h2>
 <div class="chips" id="steps">
  <button class="chip" data-v="1">1</button><button class="chip on" data-v="10">10</button>
  <button class="chip" data-v="100">100</button><button class="chip" data-v="1000">1000</button>
 </div>
 <div class="inl"><input id="nst" type="number" inputmode="numeric" value="10" min="1"></div>
 <div class="two"><button class="btn" id="mi">◀ Rentrer</button><button class="btn" id="mo">Sortir ▶</button></div>
</div>

<div class="card">
 <h2>Durée</h2>
 <div class="row"><input type="range" id="dur" min="1" max="100" value="10" style="flex:1"><b id="durv" style="min-width:64px;text-align:right">1,0 s</b></div>
 <div class="two" style="margin-top:10px"><button class="btn" id="di">◀ Rentrer</button><button class="btn" id="do">Sortir ▶</button></div>
 <div class="small">Maintenir appuyé :</div>
 <div class="two" style="margin-top:6px"><button class="btn" id="hi">◀ ◀</button><button class="btn" id="ho">▶ ▶</button></div>
</div>

<div class="card">
 <h2>Position cible</h2>
 <div class="inl"><input id="tg" type="number" inputmode="numeric" placeholder="ex. 12500"><button class="btn pri" id="go">Aller</button></div>
 <div class="chips" id="mem"></div>
 <div class="small">Appui long sur une mémoire = enregistrer la position actuelle.</div>
</div>

<div class="card">
 <h2>Moteur</h2>
 <div class="row"><span>Vitesse</span><b id="spv">-</b></div>
 <input type="range" id="sp" min="0" max="100" value="50" style="margin:12px 0">
 <div class="chips" id="spd"><button class="chip" data-v="100">Lente</button><button class="chip" data-v="400">Moyenne</button><button class="chip" data-v="1200">Rapide</button></div>
 <label class="row" style="margin-top:6px"><span>Bloqué au repos<br><span class="small" style="margin:0">bobines alimentées : garde la position, le moteur chauffe un peu</span></span>
 <input type="checkbox" id="hold" style="width:26px;height:26px;accent-color:var(--ac)"></label>
</div>

<div class="card"><details><summary>Réglages</summary>
 <div style="margin-top:12px">
 <h2>Définir la position actuelle</h2>
 <div class="inl"><input id="sy" type="number" inputmode="numeric" placeholder="ex. 0"><button class="btn" id="syb">Définir</button></div>
 <div class="small">Ne fait pas bouger le moteur : la position affichée prend cette valeur.<br>
 Micro-pas : <b id="sm">-</b> · Réglages complets : <a id="adm" style="color:var(--ac)" href="#">serveur de gestion</a></div></div>
</details></div>

<button class="stop" id="stop">STOP</button>
<div class="toast" id="toast"></div>

<script>
const $=id=>document.getElementById(id);let S={},start=null,lastT=null,holdT=null;
const toast=m=>{const t=$('toast');t.textContent=m;t.classList.add('on');clearTimeout(t._h);t._h=setTimeout(()=>t.classList.remove('on'),1800)};
async function api(u){try{const r=await fetch(u,{cache:'no-store'});const j=await r.json();if(j.e)toast(j.e);show(j);return j}catch(e){toast('Pas de connexion')}}
function show(j){if(!j||j.p===undefined)return;S=j;
 if(j.t!==lastT){lastT=j.t;start=j.p}
 $('p').textContent=j.p;$('t').textContent=j.t;$('x').textContent=j.x;$('sm').textContent='1/'+j.sm;
 $('tc').textContent=j.tc===null?'T --.-':j.tc.toFixed(1)+' °C';
 $('pc').classList.toggle('mv',!!j.m);
 $('st').textContent=j.m?(j.t>j.p?'Sortie':'Rentrée'):'Prêt';
 const tot=Math.abs(j.t-start),d=Math.abs(j.p-start);$('bar').style.width=(j.m&&tot?Math.min(100,d*100/tot):0)+'%';
 if(!spDrag){$('sp').value=s2r(j.sps);spTxt(j.sps)}
 document.querySelectorAll('#spd .chip').forEach(c=>c.classList.toggle('on',Math.abs(+c.dataset.v-j.sps)<j.sps*0.03));
 $('hold').checked=!!j.h;
 ['mi','mo','di','do','go','syb','sp'].forEach(i=>$(i).classList.toggle('off',!!j.m));}
// vitesse : curseur logarithmique 20 .. 4000 pas/s
let spDrag=false;const r2s=r=>Math.round(20*Math.pow(200,r/100)),s2r=s=>Math.round(100*Math.log(Math.max(20,s)/20)/Math.log(200));
function spTxt(s){const tpm=S.sm?(s*60/(200*S.sm)):0;$('spv').textContent=s+' pas/s · '+(tpm<10?tpm.toFixed(1):Math.round(tpm))+' tr/min'}
setInterval(()=>api('/api/state'),400);api('/api/state');
// impulsions
document.querySelectorAll('#steps .chip').forEach(c=>c.onclick=()=>{document.querySelectorAll('#steps .chip').forEach(x=>x.classList.remove('on'));c.classList.add('on');$('nst').value=c.dataset.v});
const n=()=>Math.max(1,parseInt($('nst').value||'1'));
$('mi').onclick=()=>api('/api/move?n='+(-n()));$('mo').onclick=()=>api('/api/move?n='+n());
// duree
const dur=()=>+$('dur').value*100;const fmt=()=>$('durv').textContent=(dur()/1000).toFixed(1).replace('.',',')+' s';$('dur').oninput=fmt;fmt();
$('di').onclick=()=>api('/api/jog?d=-1&ms='+dur());$('do').onclick=()=>api('/api/jog?d=1&ms='+dur());
function hold(b,d){const go=e=>{e.preventDefault();b.classList.add('hold');api('/api/jog?d='+d+'&ms=500');clearInterval(holdT);holdT=setInterval(()=>api('/api/jog?d='+d+'&ms=500'),200)};
 const up=e=>{if(!b.classList.contains('hold'))return;e.preventDefault();b.classList.remove('hold');clearInterval(holdT);api('/api/halt')};
 b.addEventListener('pointerdown',go);['pointerup','pointerleave','pointercancel'].forEach(t=>b.addEventListener(t,up));}
hold($('hi'),-1);hold($('ho'),1);
// cible
$('go').onclick=()=>{const v=$('tg').value;if(v==='')return toast('Entrer une position');api('/api/goto?p='+parseInt(v))};
let M=[];try{M=JSON.parse(localStorage.getItem('mem')||'[]')}catch(e){}
function mem(){const m=$('mem');m.innerHTML='';for(let i=0;i<4;i++){const b=document.createElement('button');b.className='chip';b.textContent=M[i]!=null?M[i]:'M'+(i+1);let lp=null,long=false;
 b.onpointerdown=()=>{long=false;lp=setTimeout(()=>{long=true;M[i]=S.p;try{localStorage.setItem('mem',JSON.stringify(M))}catch(e){}mem();toast('Mémoire '+(i+1)+' = '+S.p)},700)};
 b.onpointerup=()=>{clearTimeout(lp);if(!long&&M[i]!=null){$('tg').value=M[i];api('/api/goto?p='+M[i])}};b.onpointerleave=()=>clearTimeout(lp);m.appendChild(b)}}
mem();
// reglages
document.querySelectorAll('#spd .chip').forEach(c=>c.onclick=()=>api('/api/speed?sps='+c.dataset.v));
$('sp').oninput=()=>{spDrag=true;spTxt(r2s(+$('sp').value))};
$('sp').onchange=()=>{spDrag=false;api('/api/speed?sps='+r2s(+$('sp').value))};
$('hold').onchange=()=>api('/api/hold?on='+($('hold').checked?1:0));
$('syb').onclick=()=>{const v=$('sy').value;if(v==='')return toast('Entrer une valeur');if(confirm('La position actuelle devient '+v+' ?'))api('/api/sync?p='+parseInt(v))};
$('adm').href='http://'+location.hostname+':6060/';
$('stop').onclick=()=>{clearInterval(holdT);api('/api/halt')};
// mode nuit
const nuit=v=>{document.body.classList.toggle('nuit',v);try{localStorage.setItem('nuit',v?1:0)}catch(e){}};
try{nuit(localStorage.getItem('nuit')==='1')}catch(e){}
$('nuit').onclick=()=>nuit(!document.body.classList.contains('nuit'));
</script></body></html>)rawliteral";

// -------------------------------------------------------
static void send_state(const char* err = nullptr) {
  char buf[300];
  char tc[16];
  float t;
  if (astro_temp(&t)) dtostrf(t, 1, 2, tc); else strcpy(tc, "null");
  snprintf(buf, sizeof(buf),
           "{\"p\":%ld,\"t\":%ld,\"m\":%d,\"x\":%ld,\"tc\":%s,\"sm\":%d,\"sps\":%lu,\"h\":%d,\"j\":%d%s%s%s}",
           astro_position(), astro_target(), astro_moving() ? 1 : 0, astro_maxstep(), tc,
           astro_stepmode(), astro_sps(), astro_holding() ? 1 : 0, astro_jogdir(),
           err ? ",\"e\":\"" : "", err ? err : "", err ? "\"" : "");
  ctl->sendHeader("Cache-Control", "no-store");
  ctl->send(200, "application/json", buf);
}

void astro_ctl_start(void) {
  ctl_port = astro_ctl_websrvr_enabled() ? 8080 : 80;
  ctl = new WebServer(ctl_port);
  ctl->on("/", HTTP_GET, []() {
    ctl->sendHeader("Cache-Control", "no-cache");
    ctl->send_P(200, "text/html; charset=utf-8", CTL_PAGE);
  });
  ctl->on("/api/state", HTTP_GET, []() { send_state(); });
  ctl->on("/api/move", HTTP_GET, []() { send_state(astro_move_rel(ctl->arg("n").toInt())); });
  ctl->on("/api/goto", HTTP_GET, []() {
    if (!ctl->hasArg("p")) return send_state("Position manquante");
    send_state(astro_goto(ctl->arg("p").toInt()));
  });
  ctl->on("/api/jog", HTTP_GET, []() { send_state(astro_jog(ctl->arg("d").toInt(), ctl->arg("ms").toInt())); });
  ctl->on("/api/halt", HTTP_GET, []() { send_state(astro_halt()); });
  ctl->on("/api/sync", HTTP_GET, []() { send_state(astro_sync(ctl->arg("p").toInt())); });
  ctl->on("/api/speed", HTTP_GET, []() { send_state(astro_speed(ctl->arg("sps").toInt())); });
  ctl->on("/api/hold", HTTP_GET, []() { send_state(astro_hold(ctl->arg("on").toInt() != 0)); });
  ctl->onNotFound([]() {
    ctl->sendHeader("Location", "/");
    ctl->send(302, "text/plain", "");
  });
  ctl->begin();
}

void astro_ctl_loop(void) {
  if (ctl) ctl->handleClient();
}

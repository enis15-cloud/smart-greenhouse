// Web panelinin sayfasi. Tarayiciya oldugu gibi gonderilir.
#pragma once
#include <Arduino.h>

const char PANEL_HTML[] PROGMEM = R"HTML(<!doctype html>
<html lang="tr"><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<meta name="theme-color" content="#0c181c"><title>Sera | Canlı panel</title>
<style>
:root{color-scheme:dark;--bg:#0c181c;--card:#13262c;--text:#e8f2f0;--muted:#a2b9b8;--green:#a5cf9a;--teal:#76c8c5}
*{box-sizing:border-box}body{margin:0;background:var(--bg);color:var(--text);font-family:system-ui,-apple-system,Segoe UI,sans-serif}
main{max-width:1000px;margin:auto;padding:36px 22px 24px}.brand{display:flex;align-items:center;gap:10px;color:var(--green);font-weight:650;letter-spacing:.14em;font-size:13px}
svg{width:24px;height:24px;fill:none;stroke:currentColor;stroke-width:1.7;stroke-linecap:round;stroke-linejoin:round;flex-shrink:0}
header{display:flex;justify-content:space-between;align-items:flex-end;gap:18px;flex-wrap:wrap;margin:28px 0}h1{font-size:clamp(28px,5vw,44px);font-weight:550;letter-spacing:-.04em;margin:0 0 10px}p{color:var(--muted);line-height:1.6;margin:0}
.status{font-size:13px;display:flex;gap:8px;align-items:center}.dot{width:8px;height:8px;background:#8f9999;border-radius:50%}.live .dot{background:var(--green)}
.grid{display:grid;grid-template-columns:repeat(2,minmax(0,1fr));gap:14px}.card{background:var(--card);border:1px solid #284047;border-radius:18px;padding:23px;min-width:0}.label{display:flex;gap:10px;align-items:center;color:var(--muted);font-size:14px}.label svg{color:var(--teal)}.soil .label svg{color:var(--green)}
.reading{display:flex;align-items:baseline;flex-wrap:wrap;gap:10px;margin:18px 0 10px}.value{font-size:clamp(32px,6vw,48px);font-weight:550;letter-spacing:-.04em;font-variant-numeric:tabular-nums}.unit{font-size:16px;color:var(--muted)}.note{font-size:12px;color:var(--muted)}.wide{grid-column:1/-1}.wide .reading{margin-bottom:4px}.foot{display:flex;justify-content:space-between;gap:14px;flex-wrap:wrap;margin:22px 0;font-size:12px;color:var(--muted)}
.devices{display:flex;gap:20px;flex-wrap:wrap;padding:18px 0;border-top:1px solid #284047;color:var(--muted);font-size:13px}.device{display:flex;gap:9px;align-items:center}.stale .value{opacity:.45}
.ctl{display:flex;flex-direction:column;align-items:flex-start;gap:16px}.ctl .label{color:var(--text);font-size:16px}.ctl .note{margin-top:6px}
.label .lamp{color:var(--muted)}.on .label .lamp{color:var(--green)}
.seg{display:flex;max-width:100%;border:1px solid #284047;border-radius:12px;overflow:hidden}.seg button{font:inherit;font-size:14px;min-height:44px;padding:0 16px;border:0;border-left:1px solid #284047;background:transparent;color:var(--muted);cursor:pointer}.seg button:first-child{border-left:0}.seg button[aria-pressed=true]{background:#2c4a50;color:var(--text)}.seg button:focus-visible,.plain:focus-visible{outline:2px solid var(--teal);outline-offset:-2px}
.desc{font-size:14px;margin-top:10px}.desc.big{font-size:17px;color:var(--text)}.warn{color:#f0b48a!important}
select,input{font:inherit;font-size:15px;min-height:44px;padding:0 12px;border-radius:12px;border:1px solid #284047;background:var(--bg);color:var(--text);max-width:100%}#bitki{margin-top:14px;width:360px}
.btn{font:inherit;font-size:14px;min-height:44px;padding:0 16px;border-radius:12px;border:1px solid #3c5f66;background:transparent;color:var(--text);cursor:pointer}.btn:disabled{opacity:.45;cursor:default}.btn:focus-visible,select:focus-visible,input:focus-visible,summary:focus-visible{outline:2px solid var(--teal);outline-offset:2px}
.row{display:flex;gap:12px;flex-wrap:wrap;align-items:center;margin:16px 0 10px}.inline{font-size:14px;color:var(--muted);display:flex;gap:8px;align-items:center}
.fields{display:flex;gap:12px;flex-wrap:wrap;align-items:flex-end;margin-top:14px}.fields label{display:flex;flex-direction:column;gap:5px;font-size:13px;color:var(--muted)}.fields input{width:150px}
.bar{position:relative;height:14px;border-radius:7px;background:var(--bg);margin:16px 0 8px;overflow:hidden}.bar i{position:absolute;inset:0 auto 0 0;background:var(--teal)}.bar b{position:absolute;top:0;bottom:0;width:2px;background:var(--text)}
details{margin-top:14px;border-top:1px solid #284047;padding-top:6px}summary{cursor:pointer;min-height:44px;display:flex;align-items:center;font-size:14px;color:var(--teal)}ol{padding-left:20px;margin:10px 0 0;font-size:14px;line-height:1.7}li{margin-bottom:12px}
.toast:empty{display:none}.toast{position:fixed;left:50%;transform:translateX(-50%);bottom:18px;z-index:5;margin:0;background:#3a2a1f;border:1px solid #7a553a;border-radius:12px;padding:12px 18px;max-width:92vw;font-size:14px}
.cam img{display:block;width:100%;max-width:640px;border-radius:12px;margin-bottom:12px;background:#0c181c}.cam a{display:inline-flex;align-items:center;text-decoration:none}[hidden]{display:none!important}
h2{font-size:14px;font-weight:550;color:var(--muted);margin:28px 0 12px}.plain{font:inherit;font-size:13px;min-height:44px;background:none;border:0;color:var(--teal);cursor:pointer;padding:0}.devices{margin-top:22px;align-items:center;justify-content:space-between}.msg{color:#f0b48a;font-size:13px;min-height:20px;margin-top:10px}
@media(max-width:560px){.ctl{grid-column:1/-1}}
@media(max-width:440px){main{padding:24px 14px}.card{padding:16px}.grid{gap:10px}.label{font-size:12px;gap:6px}.label svg{width:20px}.value{font-size:32px}}
</style></head><body>
<svg aria-hidden="true" style="position:absolute;width:0;height:0;overflow:hidden"><defs>
<symbol id="drop" viewBox="0 0 24 24"><path d="M12 2C9 7 5 10 5 15a7 7 0 0 0 14 0c0-5-4-8-7-13Z"/><path d="M8 15a4 4 0 0 0 4 4"/></symbol>
<symbol id="temp" viewBox="0 0 24 24"><path d="M9 14V5a3 3 0 0 1 6 0v9a5 5 0 1 1-6 0Z"/><path d="M12 7v10"/><circle cx="12" cy="18" r="1"/></symbol>
<symbol id="sun" viewBox="0 0 24 24"><circle cx="12" cy="12" r="4"/><path d="M12 2v2m0 16v2M2 12h2m16 0h2M5 5l2 2m10 10 2 2M5 19l2-2M17 7l2-2"/></symbol>
<symbol id="leaf" viewBox="0 0 24 24"><path d="M20 3C8 2 3 8 5 15s17 5 15-12Z M4 21 15 10"/></symbol>
<symbol id="fan" viewBox="0 0 24 24"><circle cx="12" cy="12" r="2"/><path d="M12 10C3 2 19 0 14 10M14 12c11-4 6 12-1 2M11 14C9 25-4 13 10 12"/></symbol>
<symbol id="bulb" viewBox="0 0 24 24"><path d="M9 18h6M10 21h4M8 15c-2-1.5-3-3.5-3-6a7 7 0 0 1 14 0c0 2.5-1 4.5-3 6Z"/></symbol>
<symbol id="fire" viewBox="0 0 24 24"><path d="M12 3c1 4 6 6 6 11a6 6 0 0 1-12 0c0-2 1-3.5 2-4.5 0 1.5.5 2.5 1.5 3C10 9 10 6 12 3Z"/></symbol>
</defs></svg>
<main><div class="brand"><svg><use href="#leaf"/></svg>SERA / ESP32</div>
<header><div><h1>Bitkinin dünyası.</h1><p>Toprak, hava ve ışık bir arada.</p></div><div id="status" class="status"><span class="dot"></span><span id="state">Bağlanıyor…</span></div></header><div id="msg" class="msg toast" role="alert"></div>
<section class="grid" aria-label="Sensör ölçümleri">
<article class="card soil"><div class="label"><svg><use href="#temp"/></svg>Toprak sıcaklığı</div><div class="reading"><span id="soil" class="value">—</span><span class="unit">°C</span></div><div id="soilNote" class="note">DS18B20 · ölçüm bekleniyor</div></article>
<article class="card"><div class="label"><svg><use href="#fire"/></svg>Hava sıcaklığı</div><div class="reading"><span id="air" class="value">—</span><span class="unit">°C</span></div><div id="airNote" class="note">DHT11 · ölçüm bekleniyor</div></article>
<article class="card soil"><div class="label"><svg><use href="#drop"/></svg>Toprak nemi</div><div class="reading"><span id="raw" class="value">—</span><span class="unit">HAM</span></div><div id="rawNote" class="note">Kalibrasyon bekliyor · yüzde değildir</div></article>
<article class="card"><div class="label"><svg><use href="#drop"/></svg>Havanın bağıl nemi</div><div class="reading"><span id="rh" class="value">—</span><span class="unit">%</span></div><div id="rhNote" class="note">DHT11 · ölçüm bekleniyor</div></article>
<article class="card wide"><div class="label"><svg><use href="#sun"/></svg>Ortam ışığı</div><div class="reading"><span id="lux" class="value">—</span><span class="unit">lx</span></div><div id="luxNote" class="note">BH1750 · ölçüm bekleniyor</div></article>
</section><div class="foot"><span id="updated">Henüz ölçüm alınmadı</span><span>Aynı Wi-Fi ağı · 3 saniyede bir ölçüm</span></div>
<h2>Kamera</h2><section class="card cam"><img id="camImg" alt="Bitkinin son görüntüsü" hidden><div id="camNote" class="note">Kamera bağlı değil</div><a id="camLink" class="plain" target="_blank" rel="noopener" hidden>Canlı izle</a></section><h2>Bitki ve sulama</h2><section class="grid">
<article class="card wide"><div class="label"><svg><use href="#leaf"/></svg><label for="bitki">Yetiştirdiğin bitki</label></div>
<select id="bitki"><option value="0">Arabidopsis</option><option value="1">Setaria (yeşil kirpi darı)</option><option value="2">Sorgum</option><option value="3">Kendi bitkim (elle ayarla)</option></select>
<p id="bitkiNote" class="desc"></p>
<form id="ozel" class="fields" hidden><label>Fan açılsın (°C)<input name="fan_ac" type="number" step="0.5" min="10" max="45"></label><label>Fan kapansın (°C)<input name="fan_kapat" type="number" step="0.5" min="5" max="44"></label><label>Sulama başlasın (%)<input name="nem_alt" type="number" min="10" max="85"></label><label>Sulama dursun (%)<input name="nem_ust" type="number" min="20" max="95"></label><button class="btn">Kaydet</button></form></article>
<article id="kart-pompa" class="card wide"><div class="label"><svg class="lamp"><use href="#drop"/></svg>Su pompası</div>
<p id="suNote" class="desc big" role="status"></p>
<div id="bar" class="bar" hidden><i id="barFill"></i><b id="barAlt"></b><b id="barUst"></b></div><p id="barNote" class="note" hidden></p>
<div class="row"><div class="seg" role="group" aria-label="Pompa modu"><button data-p="oto" aria-pressed="false">Otomatik</button><button data-p="kapat" aria-pressed="false">Kapalı</button></div>
<button id="sula" class="btn"></button><label class="inline">Süre <select id="sure"></select></label><button id="kilit" class="btn" hidden>Kontrol ettim, kilidi aç</button></div>
<p id="gunNote" class="note"></p>
<details id="kal"><summary>Toprak nemi kalibrasyonu</summary><p class="desc">Sensörün şu anki ham değeri: <b id="hamNow">—</b></p>
<ol><li>Sensörü sil, havada tut. Değer sabitlenince: <button class="btn" data-p="kuru">Kuru değeri kaydet</button> <span id="kuruV"></span></li>
<li>Sensörü saksıya batır, toprağı iyice sula, 10 dakika bekle: <button class="btn" data-p="islak">Islak değeri kaydet</button> <span id="islakV"></span></li></ol></details></article></section>
<h2>Fan ve LED</h2><section class="grid"><article id="kart-fan" class="card ctl"><div><div class="label"><svg class="lamp"><use href="#fan"/></svg>Fan</div><div class="note" id="fanNote">Durum bekleniyor</div></div>
<div class="seg" role="group" aria-label="Fan modu"><button data-d="fan" data-m="oto" aria-pressed="false">Otomatik</button><button data-d="fan" data-m="ac" aria-pressed="false">Aç</button><button data-d="fan" data-m="kapat" aria-pressed="false">Kapat</button></div></article><article id="kart-led" class="card ctl"><div><div class="label"><svg class="lamp"><use href="#bulb"/></svg>LED</div><div class="note" id="ledNote">Durum bekleniyor</div></div>
<div class="seg" role="group" aria-label="LED modu"><button data-d="led" data-m="oto" aria-pressed="false">Otomatik</button><button data-d="led" data-m="ac" aria-pressed="false">Aç</button><button data-d="led" data-m="kapat" aria-pressed="false">Kapat</button></div></article></section>
<div class="devices"><span></span><button id="ekran" class="plain">TFT ekranı yeniden başlat</button></div>
</main><script>
const el=id=>document.getElementById(id);
let lastSuccess=0;
const fields=[['soil','toprak_c',1,'DS18B20'],['air','hava_c',1,'DHT11'],['rh','hava_nem',0,'DHT11'],['lux','lux',0,'BH1750']];
function status(text,live){el('state').textContent=text;el('status').classList.toggle('live',live)}
let camIp=null,camTimer=0;
function kamera(ip){if(ip===camIp)return;camIp=ip;clearTimeout(camTimer);el('camLink').hidden=!ip;if(!ip){el('camImg').hidden=true;el('camNote').textContent='Kamera bağlı değil';return;}
 el('camLink').href='http://'+ip+':81/akis';el('camNote').textContent='Görüntü alınıyor…';camYenile();}
function camYenile(){if(!camIp)return;const im=new Image();const son=ok=>{if(ok){el('camImg').src=im.src;el('camImg').hidden=false;}el('camNote').textContent=ok?'Son görüntü: '+new Date().toLocaleTimeString('tr-TR'):'Kameradan görüntü alınamadı, tekrar denenecek';camTimer=setTimeout(camYenile,ok?5000:8000);};
 im.onload=()=>son(true);im.onerror=()=>son(false);im.src='http://'+camIp+'/foto.jpg?t='+Date.now();}
const kural={fan:'',led:"100 lux altında yanar, 150 lux'te söner"};
let mesgul=false;
function cihazlar(data){if(mesgul)return;for(const d of ['fan','led']){const s=data[d];el('kart-'+d).classList.toggle('on',s.acik);
 el(d+'Note').textContent=(s.acik?'Açık':'Kapalı')+' · '+(s.mod==='oto'?kural[d]:'elle ayarlandı');
 for(const b of el('kart-'+d).querySelectorAll('button'))b.setAttribute('aria-pressed',b.dataset.m===s.mod);}}
const tr=(x,d=0)=>x.toLocaleString('tr-TR',{maximumFractionDigits:d});
for(let i=1;i<=10;i++)el('sure').append(new Option(i+' sn',i));
let suAcik=false,hazirKal=null;
function sulama(d){const p=d.pompa,b=d.bitki,n=d.toprak_nem;suAcik=p.acik;
 kural.fan=tr(b.fan_ac,1)+" °C'de açılır, "+tr(b.fan_kapat,1)+" °C'de kapanır";
 if(document.activeElement!==el('bitki'))el('bitki').value=b.no;
 el('bitkiNote').textContent=(b.ideal?'Uygun gündüz sıcaklığı '+b.ideal.replace('-','–')+' °C. ':'')+'Fan '+tr(b.fan_ac,1)+" °C'de açılır. Toprak nemi %"+b.nem_alt+" altına inince sular, %"+b.nem_ust+" olunca durur.";
 el('ozel').hidden=b.no!==3;if(!el('ozel').contains(document.activeElement))for(const k of['fan_ac','fan_kapat','nem_alt','nem_ust'])el('ozel').elements[k].value=b[k];
 const M={kapali:'Otomatik sulama kapalı',kalibre_yok:'Otomatik sulama için önce aşağıdaki kalibrasyonu yap',sensor_yok:'Toprak nem sensörü okunamıyor, sulama durduruldu',sensor_havada:'Sensör toprakta görünmüyor, sulama durduruldu',kilitli:'Durduruldu: su verildi ama nem artmadı. Depoyu, hortumu ve sensörü kontrol et',sinir:'Bugünkü sulama sınırı doldu, yarın devam eder',suluyor:'Sulanıyor…',emiyor:'Suyun toprağa yayılması bekleniyor',soguk:'Toprak 10 °C altında, sulama bekletiliyor',yeterli:'Toprak yeterince nemli',bekliyor:'Toprak kuru, ölçüm doğrulanıyor'};
 el('suNote').textContent=M[p.durum]||'';el('suNote').classList.toggle('warn',/^(kilitli|sinir|sensor|soguk)/.test(p.durum));el('kart-pompa').classList.toggle('on',p.acik);
 el('bar').hidden=el('barNote').hidden=n==null;if(n!=null){el('barFill').style.width=n+'%';el('barAlt').style.left=b.nem_alt+'%';el('barUst').style.left=b.nem_ust+'%';el('barNote').textContent='Toprak nemi %'+n+' · çizgiler: %'+b.nem_alt+' sula, %'+b.nem_ust+' dur';}
 for(const x of document.querySelectorAll('#kart-pompa .seg button'))x.setAttribute('aria-pressed',x.dataset.p===p.mod);
 el('sula').textContent=p.acik?'Durdur':'Şimdi sula ('+p.sure+' sn)';el('sula').disabled=!p.acik&&p.bugun>=p.sinir;if(document.activeElement!==el('sure'))el('sure').value=p.sure;el('kilit').hidden=p.durum!=='kilitli'&&p.durum!=='sinir';
 el('gunNote').textContent='Bugün '+p.bugun+' / '+p.sinir+' sulama'+(p.son_dk>=0?' · son sulama '+(p.son_dk<1?'az önce':p.son_dk<120?p.son_dk+' dk önce':Math.round(p.son_dk/60)+' saat önce'):'');
 el('hamNow').textContent=d.toprak_ham??'—';el('kuruV').textContent=p.kuru?'kayıtlı: '+p.kuru:'';el('islakV').textContent=p.islak?'kayıtlı: '+p.islak:'';
 if(hazirKal!==p.kalibre){hazirKal=p.kalibre;el('kal').open=!p.kalibre;}
 el('raw').textContent=n!=null?n:d.toprak_ham==null?'—':tr(d.toprak_ham);el('raw').nextElementSibling.textContent=n!=null?'%':'HAM';el('rawNote').textContent=n!=null?'Kapasitif sensör · ham '+d.toprak_ham:'Kalibrasyon bekliyor · yüzde değildir';}
async function gonder(yol){mesgul=true;el('msg').textContent='';const ctrl=new AbortController();const t=setTimeout(()=>ctrl.abort(),6000);
 try{const r=await fetch(yol,{method:'POST',headers:{'X-Sera':'1'},signal:ctrl.signal});if(!r.ok){const t=await r.text();throw Error(r.status===409?t:'');}const data=await r.json();mesgul=false;sulama(data);cihazlar(data);}
 catch(e){el('msg').textContent=e.name==='Error'&&e.message||'Komut gönderilemedi. Bağlantıyı kontrol edip tekrar dene.';setTimeout(()=>{el('msg').textContent=''},9000);}finally{clearTimeout(t);mesgul=false;}}
for(const b of document.querySelectorAll('[data-p]'))b.onclick=()=>gonder('/api/pompa?islem='+b.dataset.p);
el('sula').onclick=()=>gonder('/api/pompa?islem='+(suAcik?'dur':'sula'));el('kilit').onclick=()=>gonder('/api/pompa?islem=kilitac');
el('sure').onchange=e=>{e.target.blur();gonder('/api/pompa?islem=sure&sn='+e.target.value)};el('bitki').onchange=e=>{e.target.blur();gonder('/api/bitki?no='+e.target.value)};
el('ozel').onsubmit=e=>{e.preventDefault();const q=new URLSearchParams(new FormData(e.target));document.activeElement.blur();gonder('/api/bitki?no=3&'+q)};
for(const b of document.querySelectorAll('[data-d]'))b.onclick=()=>gonder('/api/kontrol?cihaz='+b.dataset.d+'&mod='+b.dataset.m);
el('ekran').onclick=()=>gonder('/api/ekran');
async function poll(){const ctrl=new AbortController();const timeout=setTimeout(()=>ctrl.abort(),4500);try{
 const response=await fetch('/api/durum',{cache:'no-store',signal:ctrl.signal});if(!response.ok)throw Error('HTTP');const data=await response.json();cihazlar(data);sulama(data);kamera(data.kamera);
 if(!data.hazir){status('İlk ölçüm bekleniyor',false);return;}
 lastSuccess=Date.now();document.querySelector('.grid').classList.toggle('stale',data.yas_ms>10000);
 for(const [id,key,digits,label] of fields){const n=data[key];el(id).textContent=Number.isFinite(n)?n.toLocaleString('tr-TR',{minimumFractionDigits:digits,maximumFractionDigits:digits}):'—';el(id+'Note').textContent=Number.isFinite(n)?label:label+' · okunamadı';}
 status(data.yas_ms>10000?'Ölçüm gecikiyor':'Canlı bağlantı',data.yas_ms<=10000);
 el('updated').textContent='Son ölçüm: '+new Date(Date.now()-data.yas_ms).toLocaleTimeString('tr-TR');
 }catch(e){status('ESP32’ye ulaşılamıyor',false);document.querySelector('.grid').classList.add('stale');el('updated').textContent=lastSuccess?'Bağlantı kesildi · son değerler gösteriliyor':'Bağlantı bekleniyor';}
 finally{clearTimeout(timeout);setTimeout(poll,2000);}}
poll();
</script></body></html>)HTML";

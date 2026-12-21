#ifndef _LIVEPAGE_h
#define _LIVEPAGE_h

#include <Arduino.h>

// Live page (/live): reads /api/data every 5 s. Uses the CSS variables of the frontend.
const char LIVE_PAGE_HTML[] PROGMEM = R"rawliteral(
<style>
.lv-pills{display:flex;flex-wrap:wrap;gap:6px;margin-bottom:12px}
.lv-pill{background:var(--bg2);border:1px solid var(--div);border-radius:14px;padding:4px 10px;font-size:12px;color:var(--txt2)}
.lv-pill b{color:var(--txt);font-weight:500}
.lv-grid{display:grid;grid-template-columns:repeat(auto-fill,minmax(260px,1fr));gap:12px;margin-bottom:12px}
.lv-card{background:var(--card);border:1px solid var(--div);border-radius:8px;padding:12px}
.lv-card.stale,tr.stale td,td.stale{opacity:.5}
.lv-top{display:flex;justify-content:space-between;align-items:flex-start;gap:6px}
.lv-name{font-weight:500;font-size:15px}
.lv-id{font-family:monospace;font-size:12px;color:var(--pri)}
.lv-pow{font-size:30px;font-weight:600;margin:6px 0 2px}
.lv-pow span{font-size:14px;color:var(--txt2);margin-left:3px}
.lv-spark{height:46px;background:var(--bg2);border-radius:4px;margin:6px 0}
.lv-spark svg{width:100%;height:100%}
.lv-stats{display:grid;grid-template-columns:repeat(3,1fr);gap:4px;font-size:12px;border-top:1px solid var(--div);padding-top:6px}
.lv-stats span{display:block;color:var(--txt2);font-size:11px}
.lv-ren{background:none;border:none;color:var(--txt2);padding:0 8px;margin:0;font-size:16px;min-width:40px;min-height:40px;text-transform:none;letter-spacing:0;cursor:pointer}
.lv-ren:hover{background:none;box-shadow:none;color:var(--pri)}
@media(max-width:600px){#lvLc thead{display:none}#lvLc table,#lvLc tbody,#lvLc tr,#lvLc td{display:block;width:auto}
#lvLc tr{border:1px solid var(--div);border-radius:8px;margin-bottom:10px;padding:4px 0}
#lvLc td{display:flex;justify-content:space-between;gap:12px;border-bottom:none;padding:5px 10px;white-space:normal;width:auto}
#lvLc td::before{content:attr(data-label);color:var(--txt2)}#lvLc td:first-child{font-weight:500;width:auto}
#lvLc td:first-child::before{content:none}#lvLc td:last-child::before{content:none}#lvLc td:last-child button{width:100%}}
</style>
<div class='card' style='margin-bottom:12px'>
<h2>&#128200; Live</h2>
<div class='lv-pills' id='lvSys'><div class='lv-pill'>Lade ...</div></div>
<h3>LaCrosse</h3>
<div id='lvLc' style='margin-bottom:12px'><p class='info'>Noch keine LaCrosse-Sensoren empfangen.</p></div>
<h3>EC3000</h3>
<div class='lv-grid' id='lvEc'><p class='info'>Noch keine EC3000 empfangen (RFM69 mit Datenrate 20000 n&ouml;tig).</p></div>
<p class='info'>Die Daten gibt es als JSON unter <a href='/api/data'>/api/data</a>.</p>
</div>
<script>
function lvDur(s){var d=Math.floor(s/86400),h=Math.floor(s%86400/3600),m=Math.floor(s%3600/60);
 return d>0?d+'d '+h+'h':h>0?h+'h '+m+'m':m+'m '+(s%60)+'s';}
function lvAge(s){return s<60?s+' s':s<3600?Math.floor(s/60)+' min':Math.floor(s/3600)+' h';}
function lvEsc(t){return String(t).replace(/[&<>"']/g,function(c){return '&#'+c.charCodeAt(0)+';';});}
function lvSpark(v){if(!v||v.length<2)return "<svg viewBox='0 0 100 30'><line x1='0' y1='26' x2='100' y2='26' stroke='var(--div)' stroke-dasharray='3 3'/></svg>";
 var mx=Math.max.apply(null,v),mn=Math.min.apply(null,v),r=(mx-mn)||1,w=240,h=44,p=3;
 var pts=v.map(function(x,i){return (i/(v.length-1)*w).toFixed(1)+','+(h-p-(x-mn)/r*(h-2*p)).toFixed(1);}).join(' ');
 return "<svg viewBox='0 0 "+w+" "+h+"' preserveAspectRatio='none'><polygon points='0,"+h+" "+pts+" "+w+","+h+"' fill='var(--pri)' fill-opacity='.18'/>"+
 "<polyline points='"+pts+"' fill='none' stroke='var(--pri)' stroke-width='2'/></svg>";}
function lvBat(b,id){if(b&&b.id==id)return "<span class='badge warn'>wartet auf neue ID "+lvDur(b.remaining)+"</span> <button type='button' onclick=\"lvBatGo('')\">Abbrechen</button>";
 return "<button type='button'"+(b?" disabled":"")+" title='Neue ID der n&auml;chsten 5 Minuten auf diese ID abbilden' onclick=\"lvBatGo('"+id+"')\">Batterie gewechselt</button>";}
function lvRen(t,id,b){var n=prompt('Name f\u00fcr '+id+' (leer = ohne Name):',b.getAttribute('data-n')||'');if(n===null)return;
 fetch('/api/name?type='+t+'&id='+id+'&name='+encodeURIComponent(n),{method:'POST'}).then(lvLoad);}
function lvRenBtn(t,id,n){return " <button type='button' class='lv-ren' title='Namen \u00e4ndern' data-n=\""+lvEsc(n||'')+"\" onclick=\"lvRen('"+t+"','"+id+"',this)\">&#9998;</button>";}
function lvBatGo(id){fetch('/api/lacrosse/battery?id='+id,{method:'POST'}).then(lvLoad);}
function lvDel(id){if(confirm('Sensor '+id+' aus der Liste und aus Home Assistant entfernen? Ein echter Sensor erscheint mit seinen n\u00e4chsten Telegrammen wieder.'))fetch('/api/lacrosse/remove?id='+id,{method:'POST'}).then(lvLoad);}
function lvPill(k,v){return "<div class='lv-pill'>"+k+": <b>"+v+"</b></div>";}
function lvLoad(){fetch('/api/data',{cache:'no-store'}).then(function(r){return r.json();}).then(function(d){
 document.getElementById('lvSys').innerHTML=lvPill('Laufzeit',lvDur(d.uptime))+lvPill('WLAN',d.wifiRssi+' dBm')+
  lvPill('MQTT',d.mqttEnabled?(d.mqtt?'verbunden':'getrennt'):'aus')+lvPill('Heap',Math.round(d.freeHeap/1024)+' KB')+
  lvPill('Frames/min',d.framesPerMinute)+(d.lacrosseRejected?lvPill('LaCrosse verworfen',d.lacrosseRejected):'')+lvPill('Reset',lvEsc(d.resetReason));
 if(d.ec3000.length)document.getElementById('lvEc').innerHTML=d.ec3000.map(function(e){
  return "<div class='lv-card"+(e.age>120?" stale":"")+"'><div class='lv-top'><div><div class='lv-name' translate='no'>"+lvEsc(e.name||('EC3000 '+e.id))+lvRenBtn('ec3000',e.id,e.name)+
  "</div><div class='lv-id' translate='no'>ID "+e.id+" &middot; RFM"+e.rfm+"</div></div><span class='badge "+(e.on?"ok":"warn")+"'>"+(e.on?"an":"aus")+
  " &middot; "+lvAge(e.age)+"</span></div><div class='lv-pow'>"+e.power.toFixed(1)+"<span>W</span></div>"+
  "<div class='info'>max. "+e.maxPower.toFixed(1)+" W &middot; verworfen "+e.rejected+"</div>"+
  "<div class='lv-spark'>"+lvSpark(e.history)+"</div><div class='lv-stats'><div><span>Verbrauch</span>"+e.energy.toFixed(3)+" kWh</div>"+
  "<div><span>An-Zeit</span>"+lvDur(e.onSeconds)+"</div><div><span>RSSI</span>"+e.rssi+" dBm</div></div></div>";}).join('');
 // column Temp2 only when a 2-channel sensor (TX25-IT) was received
 var lvT2=d.lacrosse.some(function(l){return l.hasTemperature2;});
 function lvTemp(has,t){return has?t.toFixed(1)+" &deg;C":"&ndash;";}
 if(d.lacrosse.length)document.getElementById('lvLc').innerHTML="<div style='overflow-x:auto'><table><thead><tr><th>Sensor</th><th>Temperatur</th>"+(lvT2?"<th>Temp2</th>":"")+"<th>Feuchte</th><th>Batterie</th><th>RSSI</th><th>Zuletzt</th><th></th></tr></thead><tbody>"+
  d.lacrosse.map(function(l){return "<tr"+(l.age>600?" class='stale'":"")+"><td><span translate='no'>"+(l.name?lvEsc(l.name)+" <span class='info'>"+l.id+"</span>":l.id)+(l.rawId!=l.id?" <span class='info'>(Funk "+l.rawId+")</span>":"")+"</span>"+lvRenBtn('lacrosse',l.id,l.name)+
  "</td><td data-label='Temperatur' translate='no'>"+lvTemp(l.hasTemperature!==false,l.temperature)+"</td>"+
  (lvT2?"<td data-label='Temp2' translate='no'"+(l.hasTemperature2&&l.age2>600?" class='stale'":"")+">"+lvTemp(l.hasTemperature2,l.temperature2)+"</td>":"")+
  "<td data-label='Feuchte' translate='no'>"+(l.hasTemperature!==false&&l.humidity>0&&l.humidity<=100?l.humidity+" %":"&ndash;")+
  "</td><td data-label='Batterie' class='"+(l.weakBattery?"batt-weak":"batt-ok")+"'>"+(l.weakBattery?"schwach":"ok")+(l.newBattery?" (neu)":"")+"</td><td data-label='RSSI' translate='no'>"+l.rssi+" dBm</td><td data-label='Zuletzt'>"+lvAge(l.age)+"</td><td>"+lvBat(d.batteryChange,l.id)+" <button type='button' title='Aus der Liste und aus Home Assistant entfernen' onclick=\"lvDel('"+l.id+"')\">Entfernen</button></td></tr>";}).join('')+"</tbody></table></div>";
}).catch(function(){document.getElementById('lvSys').innerHTML=lvPill('Verbindung','getrennt');});}
lvLoad();setInterval(lvLoad,5000);
</script>
)rawliteral";

#endif

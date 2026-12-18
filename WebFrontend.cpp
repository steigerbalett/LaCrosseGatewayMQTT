//attr myLaCrosseGateway1 initCommands 1,868950,17241#r1 9579#2r 8842#3r v
#include "WebFrontend.h"
#include "LivePage.h"
#include "DebugHelper.h"
#include <EEPROM.h>
#include "Settings.h"
#include <ESP8266httpUpdate.h>
#include "HTML.h"
#include "OTAUpdate.h"
#include "FirmwareInfo.h"
#include "Help.h"
#include "ESP8266WiFiType.h"
#include "ESPTools.h"
#include <WiFiClientSecureBearSSL.h>
#include "WebAuth.h"

static WebFrontend *s_frontend = nullptr;

bool WebAuthAllowed() { return s_frontend != nullptr && s_frontend->RequestAllowed(); }

String WifiModeToString(WiFiMode_t mode) {
  switch (mode) {
  case WiFiMode_t::WIFI_AP:     return "Accespoint";
  case WiFiMode_t::WIFI_AP_STA: return "Accespoint + Station";
  case WiFiMode_t::WIFI_OFF:    return "Off";
  case WiFiMode_t::WIFI_STA:    return "Station";
  default:                      return "";
  }
}

const char LGWMQTT_FAVICON[] PROGMEM =
  "<link rel='icon' type='image/svg+xml' "
  "href=\"data:image/svg+xml,%3Csvg xmlns='http://www.w3.org/2000/svg' viewBox='0 0 64 64'%3E"
  "%3Ccircle cx='32' cy='32' r='30' fill='%2303a9f4'/%3E"
  "%3Ctext x='32' y='44' font-size='36' text-anchor='middle' fill='white' font-family='Arial'%3E"
  "L%3C/text%3E%3C/svg%3E\">";

const char LGWMQTT_CSS[] PROGMEM =
  ":root{"
    "--pri:#03a9f4;--acc:#ff9800;"
    "--bg:#111;--bg2:#1c1c1c;--card:#1c1c1c;"
    "--txt:#e1e1e1;--txt2:#a8a7a5;--dis:#6f6f6f;"
    "--div:#2f2f2f;"
    "--ok:#4caf50;--warn:#ff9800;--err:#f44336;--info:#2196f3;"
  "}"
  "[data-theme='light']{"
    "--pri:#1976d2;--acc:#f57c00;"
    "--bg:#fafafa;--bg2:#fff;--card:#fff;"
    "--txt:#212121;--txt2:#757575;--dis:#9e9e9e;"
    "--div:#e0e0e0;"
    "--ok:#2e7d32;--warn:#f57c00;--err:#c62828;--info:#1976d2;"
  "}"
  "*{box-sizing:border-box}"
  "body{font-family:'Roboto',Arial,sans-serif;margin:0;padding:12px;"
    "background:var(--bg);color:var(--txt);line-height:1.4;transition:background .3s,color .3s}"
  ".hdr{display:flex;justify-content:space-between;align-items:center;flex-wrap:wrap;gap:8px;"
    "margin-bottom:16px;padding-bottom:8px;border-bottom:1px solid var(--div)}"
  "h1{color:var(--txt);font-size:28px;font-weight:400;margin:0}"
  ".hdr h1{flex:1;min-width:0}"
  "h2{color:var(--txt);font-size:18px;font-weight:500;margin:16px 0 12px}"
  "h3{color:var(--txt);font-size:15px;font-weight:500;margin:16px 0 8px}"
  ".theme-btn{background:var(--card);border:1px solid var(--div);border-radius:50%;"
    "width:40px;height:40px;cursor:pointer;display:flex;align-items:center;justify-content:center;"
    "font-size:18px;color:var(--txt);transition:all .3s;flex:none}"
  ".theme-btn:hover{border-color:var(--pri);background:rgba(3,169,244,.15);color:var(--txt)}"
  ".card-grid{display:grid;grid-template-columns:1fr;gap:12px;margin:12px 0}"
  ".card{background:var(--card);border-radius:8px;padding:12px;margin:0;"
    "box-shadow:0 2px 4px rgba(0,0,0,.1);transition:background .3s}"
  ".card-full{grid-column:1/-1}"
  ".tabs{display:flex;flex-wrap:wrap;align-items:center;gap:6px;margin:0 0 12px}"
  ".tabs button{margin:0;background:var(--card);color:var(--txt);border:1px solid var(--div);text-transform:none;font-size:14px}"
  ".tabs button.on{background:var(--pri);color:#fff;border-color:var(--pri)}"
  ".tabs .hwall{display:inline;margin:0 0 0 8px;font-weight:400;color:var(--txt2)}"
  "nav a{display:inline-block;padding:8px 14px;text-decoration:none;"
    "color:var(--txt2);font-size:13px;border-radius:4px;margin:2px}"
  "nav a:hover{background:rgba(3,169,244,.22);color:var(--pri);font-weight:600}"
  "table{border-collapse:collapse;width:100%;background:var(--card);"
    "border-radius:8px;overflow:hidden;box-shadow:0 2px 4px rgba(0,0,0,.1);font-size:14px}"
  "thead{background:var(--bg2)}"
  "th{padding:10px 8px;text-align:left;font-weight:500;color:var(--txt);"
    "text-transform:uppercase;font-size:11px;letter-spacing:.5px;border-bottom:1px solid var(--div)}"
  "td{padding:9px 8px;border-bottom:1px solid var(--div);color:var(--txt);font-size:14px}"
  "tbody tr:hover{background:rgba(3,169,244,.18)}"
  "tbody tr:last-child td{border-bottom:none}"
  "label{display:block;margin:4px 0 3px;color:var(--txt);font-weight:500;font-size:13px}"
  "td:first-child{vertical-align:middle;white-space:nowrap;width:1%;padding-right:16px}"
  "td label{margin:0;display:inline}"
  "input:not([type=checkbox]):not([type=radio]):not([type=submit]),"
  "select,textarea{"
    "width:100%;padding:9px;margin:3px 0 10px;border:1px solid var(--div);"
    "border-radius:4px;background:var(--bg2)!important;color:var(--txt)!important;"
    "font-size:13px;font-family:inherit;-webkit-appearance:none;appearance:none;transition:all .3s}"
  "input[type=submit],button{"
    "background:var(--pri);color:#fff;padding:9px 18px;margin:4px 4px 0 0;"
    "border:none;border-radius:4px;cursor:pointer;font-size:13px;"
    "font-weight:500;text-transform:uppercase;letter-spacing:.5px;transition:background .2s}"
  "input[type=submit]:hover,button:hover{background:#0277bd;box-shadow:0 2px 8px rgba(3,169,244,.4)}"
  "input:not([type=checkbox]):not([type=radio]):not([type=submit]):focus,"
    "select:focus,textarea:focus{"
    "outline:none;border-color:var(--pri)!important;"
    "box-shadow:0 0 0 3px rgba(3,169,244,.35)!important}"
  "::selection{background:rgba(3,169,244,.45);color:#fff}"
  ".badge{display:inline-block;padding:3px 10px;border-radius:12px;font-size:11px;font-weight:500;text-transform:uppercase}"
  ".ok{background:rgba(76,175,80,.15);color:var(--ok)}"
  ".err{background:rgba(244,67,54,.15);color:var(--err)}"
  ".warn{background:rgba(255,152,0,.15);color:var(--warn)}"
  ".batt-weak{color:var(--err);font-weight:500}"
  ".batt-ok{color:var(--ok);font-weight:500}"
  ".logbox{height:260px;border:1px solid var(--div);border-radius:4px;"
    "overflow-y:scroll;padding:6px;background:var(--bg2);font-family:monospace;font-size:12px}"
  ".logLine{padding:1px 0;color:var(--txt2)}"
  ".dataLine{color:var(--ok)}"
  "a{color:var(--pri);text-decoration:none}"
  "a:hover{color:var(--acc);text-decoration:underline}"
  "p{color:var(--txt);margin:6px 0}"
  ".info{color:var(--txt2);font-size:12px;margin:4px 0}"
  ".footer{margin-top:24px;padding-top:12px;border-top:1px solid var(--div);color:var(--txt2);font-size:12px;text-align:center}"
  ".progress-wrap{margin:16px 0}"
  ".progress-bar-bg{width:100%;background:var(--div);border-radius:4px;height:22px;overflow:hidden}"
  ".progress-bar{height:22px;background:var(--pri);border-radius:4px;"
    "transition:width .4s;text-align:center;color:#fff;font-size:12px;line-height:22px;min-width:2%}"
  "body{max-width:1400px;margin:0 auto}"
  ".card{overflow-x:auto}"
  "details summary{cursor:pointer;color:var(--pri);margin:8px 0}"
  "@media(max-width:600px){h1{font-size:22px}nav a{padding:8px 10px}}"
  "@media(min-width:768px){.card-grid{grid-template-columns:repeat(2,1fr)}}"
  "@media(min-width:1200px){.card-grid{grid-template-columns:repeat(3,1fr)}}";

const char LGWMQTT_JS_THEME[] PROGMEM =
  "<script>"
  "function toggleTheme(){"
    "var b=document.body,i=document.getElementById('ti'),t=document.getElementById('tt');"
    "if(b.getAttribute('data-theme')==='light'){"
      "b.setAttribute('data-theme','dark');"
      "i.textContent='\\uD83C\\uDF19';t.parentNode.title='Helles Design';"
      "localStorage.setItem('theme','dark');"
    "}else{"
      "b.setAttribute('data-theme','light');"
      "i.textContent='\\u2600\\uFE0F';t.parentNode.title='Dunkles Design';"
      "localStorage.setItem('theme','light');"
    "}"
  "}"
  "window.addEventListener('DOMContentLoaded',function(){"
    "var s=localStorage.getItem('theme')||'dark';"
    "var i=document.getElementById('ti'),t=document.getElementById('tt');"
    "document.body.setAttribute('data-theme',s);"
    "if(s==='light'){i.textContent='\\u2600\\uFE0F';t.parentNode.title='Dunkles Design';}"
    "else{i.textContent='\\uD83C\\uDF19';t.parentNode.title='Helles Design';}"
  "});"
  "</script>";

const char on_log[] PROGMEM =
"<script>"
"  function sendCommand() {"
"    var cmd = document.getElementById('commandText').value;"
"    var request = new XMLHttpRequest();"
"    request.open('POST', 'command', true);"
"    request.setRequestHeader('Content-Type', 'application/x-www-form-urlencoded');"
"    request.send('cmd=' + encodeURIComponent(cmd));"
"  };"
"  function clearList(what) {"
"    document.getElementById(what + 'Div').innerHTML = '';"
"    filter(what);"
"  };"
"  function filter(what) {"
"    var el = document.getElementById(what + 'DivFilter');"
"    var text0 = el.value.toLowerCase();"
"    var elements = document.getElementsByClassName(what + 'Line');"
"    var ct = 0;"
"    for (var i = 0; i < elements.length; i++) {"
"      if (elements[i].innerHTML.toLowerCase().indexOf(text0) == -1) {"
"        elements[i].style.display = 'none';"
"      } else { elements[i].style.display = 'block'; ct++; }"
"    }"
"    document.getElementById(what + 'RowCount').innerHTML = ct + ' rows';"
"  };"
"  function run() {"
"    document.getElementById('logDivFilter').onkeyup = function() { filter('log'); };"
"    document.getElementById('dataDivFilter').onkeyup = function() { filter('data'); };"
"    getLogData();"
"  };"
"  function getLogData() {"
"    if (document.getElementById('enabled').checked == true) {"
"      var request = new XMLHttpRequest();"
"      request.onreadystatechange = function () {"
"        if (this.readyState == 4 && this.status == 200 && this.responseText != null && this.responseText != '') {"
"          var lines = this.responseText.split('\\n');"
"          for (var i = 0; i < lines.length; i++) {"
"            var txt = lines[i];"
"            if (txt != '') {"
"              if (txt == 'SYS: ***CLEARLOG***') {"
"                clearList('data'); clearList('log');"
"              } else {"
"                var targetDiv = 'logDiv', scrollCheckBox = 'scrollLogDiv', prefix = 'log';"
"                if (txt.startsWith('DATA:')) {"
"                  prefix = 'data'; targetDiv = 'dataDiv'; scrollCheckBox = 'scrollDataDiv';"
"                  txt = txt.substring(5);"
"                }"
"                if (txt.startsWith('SYS:')) { txt = txt.substring(4); }"
"                txt = new Date().toLocaleTimeString('de-DE') + ': ' + txt;"
"                document.getElementById(targetDiv).innerHTML += \"<div class='\" + prefix + \"Line'>\" + txt + '</div>';"
"                filter(prefix);"
"                if (document.getElementById(scrollCheckBox).checked == true) {"
"                  var objDiv = document.getElementById(targetDiv);"
"                  objDiv.scrollTop = objDiv.scrollHeight;"
"                }"
"              }"
"            }"
"          }"
"        }"
"      };"
"      request.open('GET', 'getLogData?nc=' + Math.random(), true);"
"      request.send();"
"    }"
"    setTimeout('getLogData()', 500);"
"  };"
"</script>"
"<body onload='run()'>"
"<div class='card' style='margin-bottom:12px'>"
"  <h3>&#128196; Befehlseingabe</h3>"
"  Command: <input id='commandText' size='80' onkeydown=\"if(event.keyCode==13)sendCommand()\">"
"  <button type='button' onclick=\"sendCommand();\">Senden</button>"
"  &nbsp;&nbsp;<input type='checkbox' id='enabled' value='true' checked> Logging aktiv"
"</div>"
"<div class='card' style='margin-bottom:12px'>"
"  <h3>&#128225; LGW to FHEM</h3>"
"  <input type='checkbox' id='scrollDataDiv' value='true' checked> Scrollen"
"  <button type='button' onclick=\"clearList('data');\">Leeren</button>"
"  &nbsp;Filter: <input id='dataDivFilter'>"
"  <span id='dataRowCount' class='info'></span>"
"  <div id='dataDiv' class='logbox' style='margin-top:8px'></div>"
"</div>"
"<div class='card'>"
"  <h3>&#128202; Debug Log</h3>"
"  <input type='checkbox' id='scrollLogDiv' value='true' checked> Scrollen"
"  <button type='button' onclick=\"clearList('log');\">Leeren</button>"
"  &nbsp;Filter: <input id='logDivFilter'>"
"  <span id='logRowCount' class='info'></span>"
"  <div id='logDiv' class='logbox' style='margin-top:8px'></div>"
"</div>"
"</body>";

// ===================================================
// Konstruktor & Hilfsmethoden
// ===================================================
WebFrontend::WebFrontend(int port) : m_webserver(port) {
  m_port = port;
  m_password = "";
  m_commandCallback = nullptr;
  m_hardwareCallback = nullptr;
}

ESP8266WebServer *WebFrontend::WebServer() { return &m_webserver; }
void WebFrontend::SetCommandCallback(WFCommandCallbackType callback)   { m_commandCallback  = callback; }
void WebFrontend::SetHardwareCallback(WFHardwareCallbackType callback) { m_hardwareCallback = callback; }
void WebFrontend::SetPassword(String password) { m_password = password; }

// session token: 128 bit from the hardware random generator, new at every boot and logout,
// so a cookie cannot be guessed and an old cookie does not work any more
void WebFrontend::NewSession() {
  char buf[33];
  for (byte i = 0; i < 4; i++) snprintf_P(buf + i * 8, 9, PSTR("%08x"), ESP.random());
  m_session = buf;
}

bool WebFrontend::HasSession() {
  if (m_password.length() == 0) return true;
  if (!m_webserver.hasHeader("Cookie")) return false;
  String cookie = m_webserver.header("Cookie");
  String wanted = String(F("LGWSID=")) + m_session;
  int pos = cookie.indexOf(wanted);
  if (pos < 0) return false;
  if (pos > 0 && cookie[pos - 1] != ' ' && cookie[pos - 1] != ';') return false;
  int after = pos + wanted.length();
  return after == (int)cookie.length() || cookie[after] == ';';
}

// requests from a foreign web page (cross-site form or fetch) carry an Origin header with another host:
// they are refused, so a web page in the browser cannot flash firmware or change the settings (CSRF)
bool WebFrontend::SameOrigin() {
  if (!m_webserver.hasHeader("Origin")) return true;
  String origin = m_webserver.header("Origin");
  return origin.length() == 0 || origin.equalsIgnoreCase(String(F("http://")) + m_webserver.hostHeader());
}

bool WebFrontend::RequestAllowed() { return SameOrigin() && HasSession(); }

bool WebFrontend::IsAuthentified() {
  if (!SameOrigin()) {
    m_webserver.send(403, "text/plain", "Forbidden");
    return false;
  }
  if (HasSession()) return true;
  String header = "HTTP/1.1 301 OK\r\nLocation: /login\r\nCache-Control: no-cache\r\n\r\n";
  m_webserver.sendContent(header);
  return false;
}

String GetOption(String option, String defaultValue) {
  String result = F("<option value='");
  result += option;
  if (defaultValue == option) result += F("' selected>"); else result += F("'>");
  result += option;
  result += F("</option>");
  return result;
}

// G2/G3: the setup page as tabs, cards of hardware not found at boot hidden (switch "Alle anzeigen")
static const char SETUP_TABS[] PROGMEM =
  "<div class='tabs' id='tabs'>"
  "<button type='button' data-t='net'>&#127760; Netzwerk</button>"
  "<button type='button' data-t='radio'>&#128225; Funk</button>"
  "<button type='button' data-t='dev'>&#128296; Ger&auml;te</button>"
  "<button type='button' data-t='exp'>&#9881;&#65039; Erweitert</button>"
  "<label class='hwall'><input type='checkbox' id='hwall'> Nicht erkannte Hardware zeigen</label></div>"
  "<p class='info' id='tabempty' style='display:none'>Hier wurde beim Start keine Hardware erkannt. "
  "&bdquo;Nicht erkannte Hardware zeigen&ldquo; blendet die Einstellungen trotzdem ein.</p>";
String WebFrontend::Hw(uint8_t bit) {
  return (m_hw & (1 << bit)) ? String() : String(F(" data-hw='0'"));
}

static const char SETUP_TABS_JS[] PROGMEM =
  "<script>(function(){var t='net',a=false;try{t=sessionStorage.getItem('lgwTab')||t;}catch(e){}"
  "var tb=document.getElementById('tabs');"
  "function show(){document.querySelectorAll('[data-tab]').forEach(function(f){f.style.display=f.dataset.tab==t&&(a||f.dataset.hw!='0')?'':'none';});"
  "document.querySelectorAll('div[data-hw]').forEach(function(d){d.style.display=a?'':'none';});"
  "tb.querySelectorAll('button').forEach(function(b){b.className=b.dataset.t==t?'on':'';});"
  "document.getElementById('tabempty').style.display=document.querySelector('[data-tab=\\''+t+'\\']:not([style*=none])')?'none':'';}"
  "tb.addEventListener('click',function(e){var b=e.target.closest('button');if(!b)return;t=b.dataset.t;try{sessionStorage.setItem('lgwTab',t);}catch(x){}show();});"
  "document.getElementById('hwall').addEventListener('change',function(){a=this.checked;show();});show();"
  // G12: link every label to the field next to it (tap on the text puts the cursor in the field)
  "var k=0;document.querySelectorAll('label:not([for])').forEach(function(l){if(l.querySelector('input,select,textarea'))return;"
  "var td=l.closest('td'),c=td&&td.nextElementSibling?td.nextElementSibling.querySelector('input,select,textarea'):null;"
  "if(!c){c=l.nextElementSibling;if(c&&!/^(INPUT|SELECT|TEXTAREA)$/.test(c.tagName))c=null;}"
  "if(c){if(!c.id)c.id='f'+(k++);l.htmlFor=c.id;}});"
  // the rest: checkbox + text after it becomes one label, other fields get the text before them as name
  "document.querySelectorAll('input:not([type=hidden]):not([type=submit]),select').forEach(function(c){if(c.labels&&c.labels.length||c.getAttribute('aria-label'))return;"
  "if(c.type=='checkbox'||c.type=='radio'){var n=c.nextSibling;if(n&&n.nodeType==3&&n.textContent.trim()){var l=document.createElement('label');c.parentNode.insertBefore(l,c);l.appendChild(c);l.appendChild(n);}return;}"
  "var p=c.previousSibling,t='';while(p&&!t){t=(p.textContent||'').trim();p=p.previousSibling;}"
  "if(!t){var r=c.closest('tr');t=r&&r.cells[0]?r.cells[0].textContent.trim():'';}"
  "if(t)c.setAttribute('aria-label',t.replace(/:$/,''));});"
  // X2: warn when leaving with unsaved changes
  "var d=0;document.querySelectorAll('form').forEach(function(f){f.addEventListener('input',function(){d=1;});f.addEventListener('submit',function(){d=0;});});"
  "window.addEventListener('beforeunload',function(e){if(d){e.preventDefault();e.returnValue='';}});"
  "})();</script>";

// ===========================================================================
// BuildRadioCard() - Datenrate nur per Checkbox
// - Eine Checkbox aktiv   -> fixe Datenrate, Toggle-Zeile ausgeblendet
// - Mehrere Checkboxen    -> Toggle-Zeile wird sichtbar, Intervall einstellbar
// - Bit-Maske:  Bit0=17.241 / Bit1=9.579 / Bit2=8.842 / Bit3=6.631 / Bit4=4.800
// - Persistenz: RadioNToggleMask, RadioNToggleInterval, RadioNDataRate (fix)
// ===========================================================================
String WebFrontend::BuildRadioCard(Settings *settings, byte radioNbr) {
  String p  = "Radio" + String(radioNbr);
  String id = "r"     + String(radioNbr);

  String typeVal  = settings->Get(p + "Type",  radioNbr == 1 ? "RFM69" : "---");
  String freqVal  = settings->Get(p + "Freq",  radioNbr == 1 ? "868310" : "");
  int    mask     = settings->GetInt(p + "ToggleMask",  radioNbr == 1 ? 1 : 0);
  String interval = settings->Get(p + "ToggleInterval", "30");
  String mode     = settings->Get(p + "Mode", "lacrosse");
  String pcaIv    = settings->Get(p + "PcaInterval", "60");
  bool   isLaCrosse = mode != "ec3000" && mode != "pca301";

  int activeBits = 0;
  for (int b = 0; b < 5; b++) if (mask & (1 << b)) activeBits++;

  String result;
  result.reserve(1800);

  result += F("<div class='card' style='margin-bottom:12px'");
  if (radioNbr > 1) result += Hw(HW_RADIO1 + radioNbr - 1);   // radio 1 always, also when none was found
  result += F(">");
  result += F("<h2>&#128225; Radio #"); result += String(radioNbr); result += F("</h2>");
  result += F("<table>");

  // Typ
  result += F("<tr><td><label>Typ:</label></td><td>");
  result += F("<select name='"); result += p; result += F("Type'>");
  {
    String opt = F("<option value='---'");
    if (typeVal == "---") opt += F(" selected");
    opt += F(">--- (nicht verwendet)</option>");
    result += opt;
  }
  result += GetOption("RFM69", typeVal);
  result += GetOption("RFM95", typeVal);
  result += F("</select></td></tr>");

  // Frequenz
  result += F("<tr><td><label>Frequenz (kHz):</label></td><td>");
  result += F("<input name='"); result += p;
  result += F("Freq' size='12' maxlength='10' value='"); result += freqVal;
  result += F("'> <span class='info'>LaCrosse z.B. 868310, EC3000 868300, PCA301 868950</span></td></tr>");

  // Betriebsart: LaCrosse (Datenraten unten), EC3000 (20.000 kbps) oder PCA301 (6.631 kbps, mit Abfrage)
  result += F("<tr><td><label>Betriebsart:</label></td><td><select name='"); result += p;
  result += F("Mode' onchange='upd"); result += id; result += F("()'>");
  result += F("<option value='lacrosse'"); if (isLaCrosse) result += F(" selected"); result += F(">LaCrosse &amp; Co. (Datenraten unten)</option>");
  result += F("<option value='ec3000'"); if (mode == "ec3000") result += F(" selected"); result += F(">EC3000 Energiez&auml;hler (20.000 kbps)</option>");
  result += F("<option value='pca301'"); if (mode == "pca301") result += F(" selected"); result += F(">PCA301 Schaltsteckdosen</option>");
  result += F("</select> <span class='info'>nur RFM69, ersetzt den FHEM-Befehl</span></td></tr>");
  result += F("<tr id='"); result += id; result += F("PI'"); if (mode != "pca301") result += F(" style='display:none'");
  result += F("><td><label>PCA301-Abfrage (s):</label></td><td><input name='"); result += p;
  result += F("PcaInterval' size='6' maxlength='5' value='"); result += pcaIv;
  result += F("'> <span class='info'>Abstand der Abfragen pro Steckdose (Standard 60)</span></td></tr>");

// SS-Pin (nur für Radio 1-3 relevant)
  if (radioNbr <= 3) {
    const byte ssPinDefaults[3] = { 15, 2, 0 };  // D8, D4, D3
    int ssPin = settings->GetInt(p + "SS", ssPinDefaults[radioNbr - 1]);
    result += F("<tr><td><label>SS-Pin (GPIO):</label></td><td>");
    result += F("<select name='"); result += p; result += F("SS'>");
    const struct { int gpio; const char* label; } ssPins[] = {
      {0,  "GPIO0 (D3)"}, {2,  "GPIO2 (D4)"}, {4,  "GPIO4 (D2)"},
      {5,  "GPIO5 (D1)"}, {12, "GPIO12 (D6)"},{13, "GPIO13 (D7)"},
      {14, "GPIO14 (D5)"},{15, "GPIO15 (D8)"}
    };
    for (auto &e : ssPins) {
      result += F("<option value='"); result += String(e.gpio); result += F("'");
      if (ssPin == e.gpio) result += F(" selected");
      result += F(">"); result += e.label; result += F("</option>");
    }
    result += F("</select>");
    result += F(" <span class='info'>Standard: R1=GPIO15(D8), R2=GPIO2(D4), R3=GPIO0(D3)</span>");
    result += F("</td></tr>");
  }

  // Datenraten als Checkboxen
  // WICHTIG: name=RadioNRateB, value="1" - wird nur gesendet wenn checked
  // Bit0=17.241 / Bit1=9.579 / Bit2=8.842 / Bit3=6.631 / Bit4=4.800
  const char* rateLabels[] = {
    "17.241 kbps", "9.579 kbps", "8.842 kbps", "6.631 kbps", "4.800 kbps"
  };
  result += F("<tr id='"); result += id; result += F("RT'"); if (!isLaCrosse) result += F(" style='display:none'");
  result += F("><td><label>Datenrate(n):</label></td><td>");
  result += F("<span class='info' style='display:block;margin-bottom:6px'>"
              "&#128161; Eine Auswahl = fixe Rate &nbsp;|&nbsp; "
              "Mehrere = Toggle zwischen diesen Raten</span>");
  for (int i = 0; i < 5; i++) {
    result += F("<label style='display:inline-flex;align-items:center;"
                "gap:4px;margin-right:16px;margin-bottom:4px'>");
    result += F("<input type='checkbox' name='");
    result += p; result += F("Rate"); result += String(i);
    result += F("' value='1'");
    if (mask & (1 << i)) result += F(" checked");
    result += F(" onchange='upd"); result += id; result += F("()'>");
    result += rateLabels[i];
    result += F("</label>");
  }
  result += F("</td></tr>");

  // Toggle-Intervall - nur sichtbar wenn >1 Checkbox aktiv
  result += F("<tr id='"); result += id; result += F("TR'");
  if (activeBits <= 1 || !isLaCrosse) result += F(" style='display:none'");
  result += F("><td><label>Toggle-Intervall (s):</label></td><td>");
  result += F("<input id='"); result += id; result += F("IV' name='");
  result += p; result += F("ToggleInterval' size='6' maxlength='5' value='");
  result += interval;
  result += F("'> <span class='info'>Sekunden zwischen den Wechseln"
              " (Default: 30)</span></td></tr>");

  result += F("</table>");

  // Inline-JS: Toggle-Zeile ein-/ausblenden + Default 30s
  result += F("<script>function upd"); result += id; result += F("(){");
  result += F("var n=0;");
  for (int i = 0; i < 5; i++) {
    result += F("if(document.querySelector(\"[name='");
    result += p; result += F("Rate"); result += String(i);
    result += F("']\").checked)n++;");
  }
  result += F("var r=document.getElementById('"); result += id; result += F("TR');");
  result += F("var m=document.querySelector(\"[name='"); result += p; result += F("Mode']\").value;");
  result += F("document.getElementById('"); result += id; result += F("RT').style.display=m=='lacrosse'?'':'none';");
  result += F("document.getElementById('"); result += id; result += F("PI').style.display=m=='pca301'?'':'none';");
  result += F("r.style.display=(n>1&&m=='lacrosse')?'':'none';");
  result += F("if(n>1){var v=document.getElementById('"); result += id; result += F("IV');");
  result += F("if(!v.value||v.value==='0')v.value='30';}}</script>");

  result += F("</div>");
  return result;
}

// ===================================================
String WebFrontend::GetTop(const char *page) {
  String result;
  result += F("<!DOCTYPE HTML><html lang='de'>");
  result += F("<meta charset='utf-8'/>");
  result += F("<meta name='viewport' content='width=device-width,initial-scale=1'>");
  result += F("<head><title>");
  if (page) { result += page; result += F(" &ndash; "); }
  result += m_stateManager->GetHostname(); result += F("</title>");
  result += FPSTR(LGWMQTT_FAVICON);
  // CSS as its own file: copying 4.5 KB into every page needs a large free heap block,
  // without it the String concatenation silently drops the CSS
  result += F("<link rel='stylesheet' href='/lgw.css?v="); result += m_stateManager->GetVersion(); result += F("'>");
  result += FPSTR(LGWMQTT_JS_THEME);
  result += F("</head><body>");
  result += F("<div class='hdr'>");
  result += F("<a href='/'><h1>&#127777; LaCrosseGateway</a>");
  result += F("<span translate='no' style='font-size:14px;font-weight:400;margin-left:12px;color:var(--txt2)'>V");
  result += m_stateManager->GetVersion();
  result += F(" &mdash; "); result += GetDisplayName(); result += F("</span></h1>");
  result += F("<div class='theme-btn' role='button' title='Helles Design' onclick='toggleTheme()'>");
  result += F("<span id='ti'>&#127769;</span><span id='tt'></span></div></div>");
  return result;
}

String WebFrontend::GetNavigation() {
  String result = F("<nav style='margin-bottom:16px;padding-bottom:8px;border-bottom:1px solid var(--div)'>");
  result += F("<a href='/'>&#128200; Live</a>");
  result += F("<a href='setup'>&#9881;&#65039; Einstellungen</a>");
  result += F("<a href='hardware'>&#128296; Hardware</a>");
  result += F("<a href='ota'>&#128190; Firmware</a>");
  result += F("<a href='log'>&#128196; Log</a>");
  result += F("<a href='help'>&#10067; Hilfe</a>");
  if (m_password.length() > 0)
    result += F("<a href='login?DISCONNECT=YES'>&#128274; Abmelden</a>");
  // restart only by POST (a link or picture on a foreign web page can not restart the gateway)
  result += F("<a href='reset' style='color:var(--err)' onclick=\"if(confirm('Gateway jetzt neu starten? Es ist dann etwa 30 Sekunden nicht erreichbar.')){"
              "var f=document.createElement('form');f.method='post';f.action='reset';document.body.appendChild(f);f.submit();}return false;\">&#128260; Neustart</a>");
  result += F("</nav>");
  return result;
}

String WebFrontend::GetBottom() {
  return F("<div class='footer'><p><a href='/'>LaCrosseGateway &mdash; ESP8266 MQTT Web Frontend</a></p></div></body></html>");
}

String WebFrontend::GetRedirectToRoot(String message) {
  String result;
  result += F("<html lang='de'><head><meta charset='utf-8'><meta name='viewport' content='width=device-width,initial-scale=1'>"
              "<meta http-equiv='refresh' content='90; URL=/'></head><body style='font-family:sans-serif;padding:16px'>");
  result += message;
  // X5: back to the start page as soon as the gateway answers again
  result += F("<br><br>Neustart, bitte einen Moment warten ... Die Seite l&auml;dt sich selbst neu, sobald das Gateway wieder antwortet."
              "<script>var g=0,n=0,t=setInterval(function(){n++;var c=new AbortController();setTimeout(function(){c.abort();},2500);"
              "fetch('/',{cache:'no-store',signal:c.signal}).then(function(){if(g||n>6){clearInterval(t);location.href='/';}})"
              ".catch(function(){g=1;});},2000);</script></body></html>");
  return result;
}

String WebFrontend::BuildHardwareRow(String text1, String text2, String text3) {
  text2.replace(F("&nbsp;"), F(" ")); text3.replace(F("&nbsp;"), F(" "));   // let long values wrap on small screens
  return "<tr><td>" + text1 + "</td><td>" + text2 + "</td><td>" + text3 + "</td></tr>";
}

String WebFrontend::GetDisplayName() {
  String result;
  result += m_stateManager->GetHostname();
  result += F(" ("); result += WiFi.localIP().toString(); result += ")";
  return result;
}

void WebFrontend::Handle() {
  m_webserver.handleClient();
  OTAUpdate::HandleGitHub();   // install from GitHub: one piece per loop pass
}


String WebFrontend::SavePartial(std::initializer_list<String> keys) {
  // Heap statt Stack: Settings ~2.6KB - zwei Instanzen auf dem Stack wuerden overflow ausloesen
  Settings *existing = new Settings();
  existing->Read(m_logger);
  Settings *settings = new Settings(*existing);
  delete existing;
  for (const String& key : keys) {
    if (m_webserver.hasArg(key)) {
      settings->Add(key, m_webserver.arg(key));
    }
  }
  String result = settings->Write();
  delete settings;
  return result;
}

// password field without the stored value: the password does not go to the browser.
// Empty field = unchanged, checkbox <name>Clear removes it.
static String pwInput(Settings *settings, const char *name, int size, int maxlen, const char *placeholder) {
  bool isSet = settings->Get(name, "").length() > 0;
  String s = F("<input type='password' name='");
  s += name;
  s += F("' size='"); s += size;
  s += F("' maxlength='"); s += maxlen;
  s += F("' autocomplete='new-password' value='' placeholder='");
  s += isSet ? String(F("gespeichert (leer lassen = unver&auml;ndert)")) : String(placeholder);
  s += F("'>");
  return s;
}

static String pwClearBox(Settings *settings, const char *name) {
  if (settings->Get(name, "").length() == 0) return String();
  String s = F("<label style='display:inline;font-size:.8rem;margin-left:6px'><input type='checkbox' name='");
  s += name;
  s += F("Clear' value='1'> entfernen</label>");
  return s;
}

static bool IsPasswordKey(const String &key) {
  return key == "ctPASS" || key == "ctPASS2" || key == "mqttPass" || key == "frontPass";
}

String WebFrontend::SaveSelectedKeys(const char** keys, byte count, bool reboot) {
  Settings *existing = new Settings();
  existing->Read(m_logger);
  // copy, not via ToString/FromString: that round trip splits values containing ';' and loses the next key
  Settings *merged = new Settings(*existing);
  delete existing;

  for (byte i = 0; i < count; i++) {
    String key = String(keys[i]);
    if (IsPasswordKey(key)) {
      // the form sends passwords only when typed: empty = unchanged, <key>Clear = remove
      if (m_webserver.hasArg(key + "Clear")) merged->Add(key, "");
      else if (m_webserver.arg(key).length() > 0) merged->Add(key, m_webserver.arg(key));
      continue;
    }
    if (m_webserver.hasArg(key)) {
      String value = m_webserver.arg(key);
      if (key.endsWith("Names")) {
        value.replace(';', ',');   // name lists: ',' keeps the serial SETUP command working
      }
      merged->Add(key, value);
    } else {
      bool isCheckbox = (key == "UseWiFi"        || key == "RadioLock"       ||
                         key == "SendHumidity"    || key == "SendBatteryBeep" ||
                         key == "UseMDNS"         || key == "SendAnalog"      ||
                         key == "PRD"             || key == "IsNextion"       ||
                         key == "AddUnits"        || key == "AsDataFull"      ||
                         key == "ToggleLed"       || key == "oled13"          ||
                         key == "debug"           || key == "haDiscovery"     ||
                         key == "ec3000OnlyKnown" || key == "ec3000Afc"       ||
                         key == "lacrosseNameTopics");
      if (isCheckbox) merged->Add(key, "false");
    }
  }
  String result = merged->Write();
  delete merged;
  return result;
}

static String pwToggleBtn(const char* fieldName) {
  String s = F("<button type='button' onclick=\"var f=document.querySelector(\\\"[name='");
  s += fieldName;
  s += F("']\\\");f.type=f.type=='password'?'text':'password';this.textContent=f.type=='password'?'&#128065;':'&#128584';\" style='margin-left:4px;cursor:pointer;background:none;border:1px solid #aaa;border-radius:3px;padding:1px 5px;'>&#128065;</button>");
  return s;
}

// ===================================================
// Begin() - alle Routen
// ===================================================
void WebFrontend::Begin(StateManager *stateManager, Logger *logger) {
  m_stateManager = stateManager;
  m_logger = logger;

  const char *headerKeys[] = { "User-Agent", "Cookie", "Origin" };
  m_webserver.collectHeaders(headerKeys, sizeof(headerKeys) / sizeof(char*));
  s_frontend = this;
  NewSession();

  m_webserver.on("/", [this]() {
    if (IsAuthentified()) {
      // streamed in parts: one big String needs a large free heap block
      m_webserver.setContentLength(CONTENT_LENGTH_UNKNOWN);
      m_webserver.send(200, "text/html", "");
      m_webserver.sendContent(GetTop("Live"));
      m_webserver.sendContent(GetNavigation());
      m_webserver.sendContent_P(LIVE_PAGE_HTML);
      m_webserver.sendContent(GetBottom());
      m_webserver.sendContent("");
    }
  });

  // Changes only by POST: a GET can come from a link or a picture on any web page, without an Origin header,
  // and without a frontend password nothing else would stop it (CSRF). A foreign POST carries an Origin
  // header and is refused by IsAuthentified().
  m_webserver.on("/reset", HTTP_GET, [this]() {
    if (IsAuthentified()) {
      m_webserver.send(200, "text/html", String(F("<html lang='de'><head><meta charset='utf-8'><meta name='viewport' content='width=device-width,initial-scale=1'>"
        "<link rel='stylesheet' href='/lgw.css'></head><body style='padding:16px'><form method='post' action='/reset'>"
        "<p>Gateway jetzt neu starten? Es ist dann etwa 30 Sekunden nicht erreichbar.</p>"
        "<button type='submit'>&#128260; Neustart</button> <a href='/'>Abbrechen</a></form></body></html>")));
    }
  });

  m_webserver.on("/reset", HTTP_POST, [this]() {
    if (IsAuthentified()) { m_webserver.send(200, "text/html", GetRedirectToRoot()); delay(1000); ESP.restart(); }
  });

  m_webserver.on("/command", HTTP_POST, [this]() {
    if (IsAuthentified() && m_commandCallback != nullptr) {
      String command = m_webserver.arg("cmd");
      m_logger->println(String(F("Command from frontend: '")) + command + F("'"));
      m_commandCallback(command);
      m_webserver.send(200, "text/html", "OK");
    }
  });

  m_webserver.on("/state", [this]() {
    m_webserver.send(200, "text/xml", m_stateManager->GetXML());
  });

  // stylesheet of all pages (no login, also needed by the login page), cached by the browser;
  // ?v=<version> in the links makes the browser load it again after an update
  m_webserver.on("/lgw.css", HTTP_GET, [this]() {
    m_webserver.sendHeader("Cache-Control", "public, max-age=604800");
    m_webserver.send_P(200, "text/css", LGWMQTT_CSS);
  });

  m_webserver.on("/live", [this]() {
    if (IsAuthentified()) {
      m_webserver.setContentLength(CONTENT_LENGTH_UNKNOWN);
      m_webserver.send(200, "text/html", "");
      m_webserver.sendContent(GetTop("Live"));
      m_webserver.sendContent(GetNavigation());
      m_webserver.sendContent_P(LIVE_PAGE_HTML);
      m_webserver.sendContent(GetBottom());
      m_webserver.sendContent("");
    }
  });

  m_webserver.on("/help", [this]() {
    if (IsAuthentified()) {
      String result; result += GetTop("Hilfe"); result += GetNavigation();
      result += F("<div class='card'>"); result += FPSTR(help); result += F("</div>");
      result += GetBottom(); m_webserver.send(200, "text/html", result);
    }
  });

  m_webserver.on("/hardware", [this]() {
  if (!IsAuthentified()) return;

  uint32_t freeHeap = ESP.getFreeHeap();

  m_webserver.setContentLength(CONTENT_LENGTH_UNKNOWN);
  m_webserver.send(200, "text/html", "");
  m_webserver.sendContent(GetTop("Hardware") + GetNavigation());

  // Tabelle mit Kopfzeile
  String result = F("<div class='card'>"
                    "<h2>&#128296; Hardware Info</h2>"
                    "<table>"
                    "<thead><tr>"
                    "<th>Komponente</th>"
                    "<th>Info</th>"
                    "<th>Details</th>"
                    "</tr></thead>"
                    "<tbody>");
  m_webserver.sendContent(result);

  // MCU und Flash
  {
    const char *board =
#if defined(ARDUINO_ESP8266_NODEMCU_ESP12E) || defined(ARDUINO_ESP8266_NODEMCU)
      "NodeMCU v2 (ESP-12E)";
#elif defined(ARDUINO_ESP8266_WEMOS_D1MINI)
      "Wemos D1 mini";
#elif defined(ARDUINO_ESP8266_ESP12)
      "ESP-12E";
#else
      "ESP8266";
#endif
    String mcu = esp_is_8285() ? F("ESP8285") : F("ESP8266EX");
    mcu += F("&nbsp;@&nbsp;"); mcu += String(ESP.getCpuFreqMHz()); mcu += F("&nbsp;MHz");
    String mcuDetails = F("Chip-ID:&nbsp;"); mcuDetails += String(ESP.getChipId(), HEX);
    mcuDetails += F("&nbsp;Firmware&nbsp;f&uuml;r:&nbsp;"); mcuDetails += board;
    m_webserver.sendContent(BuildHardwareRow("MCU", mcu, mcuDetails));

    FlashMode_t fm = ESP.getFlashChipMode();
    const char *modeName = fm == FM_QIO ? "QIO" : fm == FM_QOUT ? "QOUT" : fm == FM_DIO ? "DIO" : fm == FM_DOUT ? "DOUT" : "?";
    String flash = String(ESP.getFlashChipRealSize() / 1048576.0, 1); flash += F("&nbsp;MB&nbsp;");
    flash += modeName; flash += F("&nbsp;"); flash += String(ESP.getFlashChipSpeed() / 1000000); flash += F("&nbsp;MHz");
    String flashDetails = F("Konfiguriert:&nbsp;"); flashDetails += String(ESP.getFlashChipSize() / 1048576.0, 1);
    flashDetails += F("&nbsp;MB&nbsp;Sketch:&nbsp;"); flashDetails += String(ESP.getSketchSize() / 1024);
    flashDetails += F("&nbsp;KB&nbsp;frei:&nbsp;"); flashDetails += String(ESP.getFreeSketchSpace() / 1024); flashDetails += F("&nbsp;KB");
    if (ESP.getFlashChipRealSize() != ESP.getFlashChipSize()) flashDetails += F("&nbsp;&#9888;&nbsp;Gr&ouml;&szlig;e passt nicht");
    m_webserver.sendContent(BuildHardwareRow("Flash", flash, flashDetails));
  }

  // ESP8266 Core
  m_webserver.sendContent(BuildHardwareRow(
    "ESP8266",
    "Core:&nbsp;" + String(ESP.getCoreVersion()) +
    "&nbsp;SDK:&nbsp;" + String(ESP.getSdkVersion()),
    "Heap:&nbsp;" + String(freeHeap) +
    "&nbsp;Reset:&nbsp;" + ESP.getResetReason()
  ));

  // Zeile 2: WiFi
  m_webserver.sendContent(BuildHardwareRow(
    "WiFi",
    String(WiFi.RSSI()) + "&nbsp;dBm&nbsp;" +
    "Mode:&nbsp;" + WifiModeToString(WiFi.getMode()),
    "Connect-Time:&nbsp;" +
    String(m_stateManager->GetWiFiConnectTime(), 1) + "&nbsp;s"
  ));

  // Zeile 3..N: Callback-Daten
  if (m_hardwareCallback != nullptr) {
  String cbData = m_hardwareCallback();
  int start = 0;
  while (start < (int)cbData.length()) {
    int nl = cbData.indexOf('\n', start);
    if (nl < 0) nl = cbData.length();
    String line = cbData.substring(start, nl);
    line.trim();
    if (line.length() > 0) {
      String col1 = "", col2 = "", col3 = "";
      int t1 = line.indexOf('\t');
      if (t1 < 0) {
        col1 = line;
      } else {
        col1 = line.substring(0, t1);
        int t2 = line.indexOf('\t', t1 + 1);
        if (t2 < 0) {
          col2 = line.substring(t1 + 1);
        } else {
          col2 = line.substring(t1 + 1, t2);
          col3 = line.substring(t2 + 1);
        }
      }
      m_webserver.sendContent(BuildHardwareRow(col1, col2, col3));
    }
    start = nl + 1;
  }
}

  m_webserver.sendContent(F("</tbody></table>"));
  // all status values as FHEM/the state XML know them, for experts
  m_webserver.sendContent(F("<details><summary>Alle Statuswerte</summary>"));
  m_webserver.sendContent(m_stateManager->GetHTML());
  m_webserver.sendContent(F("</details></div>"));
  m_webserver.sendContent(GetBottom());
  m_webserver.sendContent("");
});

    m_webserver.on("/ota", [this]() {
    if (!IsAuthentified()) return;

    // Install from GitHub: the page sends only tag, file name and the SHA-256 digest GitHub states
    String task = m_webserver.arg("task");
    if (task == "download") {
      if (m_webserver.method() != HTTP_POST) {
        m_webserver.send(405, "application/json", F("{\"ok\":false,\"message\":\"POST\"}"));
        return;
      }
      String error = OTAUpdate::StartGitHub(m_webserver.arg("tag"), m_webserver.arg("file"), m_webserver.arg("sha256"));
      if (error.length() == 0) {
        m_logger->println(String(F("GitHub-Update gestartet: ")) + m_webserver.arg("tag") + " " + m_webserver.arg("file"));
        m_webserver.send(200, "application/json", F("{\"ok\":true}"));
      } else {
        error.replace("\"", "'");
        m_webserver.send(400, "application/json", String(F("{\"ok\":false,\"message\":\"")) + error + F("\"}"));
      }
      return;
    }
    if (task == "downloadstatus") {
      m_webserver.sendHeader(F("Cache-Control"), F("no-store"));
      m_webserver.send(200, "application/json", OTAUpdate::GitHubStatusJson());
      return;
    }

    String result; result += GetTop("Firmware"); result += GetNavigation();
    result += F("<div class='card' style='margin-bottom:12px'>");
    result += F("<p><a href='/update'><button type='button'>&#128190; Firmware-Datei hochladen</button></a></p>");
    result += F("<h2>&#127381; Firmware-Info</h2><table>");
    result += F("<tr><td>Installierte Version:</td><td><span class='badge ok'>V");
    result += m_stateManager->GetVersion();
    result += F("</span></td></tr>");
    result += F("<tr><td>Release-Datei f&uuml;r dieses Board:</td><td><code>");
    result += OTAUpdate::DefaultAssetName();
    result += F("</code></td></tr>");
    result += FirmwareInfo::BuildRows();
    result += F("</table></div>");

    result += F("<div class='card' style='margin-bottom:12px'>");
    result += F("<h2>&#128190; Verf&uuml;gbare Releases</h2>");
    result += F("<p class='info'>&#11015; l&auml;dt die .bin-Datei herunter (Installation &uuml;ber <a href='/update'>Firmware-Datei hochladen</a>). "
                "&#11014; Per OTA installieren / Downgrade: das Gateway l&auml;dt die Datei selbst von GitHub, pr&uuml;ft die SHA-256-Pr&uuml;fsumme "
                "und startet danach neu.</p>");
    result += F("<p><label><input type='checkbox' id='showBetas'> Beta-Versionen anzeigen</label></p>");
    result += F("<div id='otaState' style='display:none'><p id='otaText' class='info'></p>"
                "<div class='progress-bar-bg'><div id='otaBar' class='progress-bar' style='width:0%'>0%</div></div></div>");
    result += F("<script>var LGW_CURRENT='");
    result += m_stateManager->GetVersion();
    result += F("',LGW_FILE='");
    result += OTAUpdate::DefaultAssetName();
    result += F("';</script>");
    // the page is sent in pieces: the script alone is several KB
    m_webserver.setContentLength(CONTENT_LENGTH_UNKNOWN);
    m_webserver.send(200, "text/html", "");
    m_webserver.sendContent(result);
    result = String();
    m_webserver.sendContent(F(R"JS(<script>
// relDiv follows the script: start once the page is complete
window.addEventListener('DOMContentLoaded',function(){
var API='https://api.github.com/repos/steigerbalett/LaCrosseGatewayMQTT/releases?per_page=30';
var TAG=/^v[0-9A-Za-z._-]{1,39}$/;
// 1.39.57 < 1.39.58b1 < 1.39.58: letters after the numbers (b1, -beta2, -rc1) mark a pre-release
function parseVer(v){
  v=String(v||'').trim().replace(/^[vV]/,'');
  var m=/^(\d+)(?:\.(\d+))?(?:\.(\d+))?(?:[-._]?([A-Za-z]+)[-._]?(\d*))?/.exec(v)||[];
  var r=1000,s=(m[4]||'').toLowerCase();
  if(s){r={dev:100,alpha:200,a:200,beta:300,b:300,rc:400}[s]||0;r+=parseInt(m[5],10)||0;}
  return [parseInt(m[1],10)||0,parseInt(m[2],10)||0,parseInt(m[3],10)||0,r];
}
function cmpVer(a,b){var x=parseVer(a),y=parseVer(b);for(var i=0;i<4;i++){if(x[i]!==y[i])return x[i]<y[i]?-1:1;}return 0;}
function isBeta(r){return r.prerelease||parseVer(r.tag_name)[3]<1000;}
function el(tag,text,attrs){var e=document.createElement(tag);if(text!==undefined)e.textContent=text;for(var k in(attrs||{}))e.setAttribute(k,attrs[k]);return e;}
var out=document.getElementById('relDiv'),betas=document.getElementById('showBetas');
var stored=null;try{stored=localStorage.getItem('lgw_show_betas');}catch(e){}
// default: betas are shown when the gateway runs a beta
betas.checked=(stored===null)?parseVer(LGW_CURRENT)[3]<1000:(stored==='1');
betas.addEventListener('change',function(){try{localStorage.setItem('lgw_show_betas',betas.checked?'1':'0');}catch(e){}load();});
function setState(text,pct,err){
  document.getElementById('otaState').style.display='block';
  var t=document.getElementById('otaText');t.textContent=text;t.style.color=err?'var(--err)':'';
  var b=document.getElementById('otaBar');
  if(pct===null){b.parentNode.style.display='none';}else{b.parentNode.style.display='block';b.style.width=Math.max(2,pct)+'%';b.textContent=pct+'%';}
}
function waitRestart(n){
  setState('Gateway startet neu ... ('+n+' s)',100);
  if(n<=0){location.href='/ota';return;}
  setTimeout(function(){
    if(n%3){waitRestart(n-1);return;}
    fetch('/ota?task=downloadstatus',{cache:'no-store'}).then(function(r){return r.json();}).then(function(d){
      if(d.state==='done'){waitRestart(n-1);}else{location.href='/ota';}
    }).catch(function(){waitRestart(n-1);});
  },1000);
}
function poll(){
  fetch('/ota?task=downloadstatus',{cache:'no-store'}).then(function(r){return r.json();}).then(function(d){
    var pct=d.total>0?Math.floor(d.done*100/d.total):0;
    if(d.state==='pending'){setState(d.message,0);setTimeout(poll,1000);}
    else if(d.state==='downloading'){setState('Lade '+d.file+' ('+d.tag+'): '+Math.round(d.done/1024)+' von '+Math.round(d.total/1024)+' KB',pct);setTimeout(poll,1000);}
    else if(d.state==='done'){setState(d.message,100);setTimeout(function(){waitRestart(30);},2000);}
    else if(d.state==='failed'){setState('Update fehlgeschlagen: '+d.message,null,true);lock(false);}
    else{setState('Kein Update aktiv',null);lock(false);}
  }).catch(function(){setTimeout(poll,2000);});
}
function lock(on){Array.prototype.forEach.call(document.querySelectorAll('.otaBtn'),function(b){b.disabled=on;});}
function install(rel,asset,cmp){
  var what=cmp>0?'Downgrade auf '+rel.tag_name+' (\u00e4lter als '+LGW_CURRENT+')?':rel.tag_name+' per OTA installieren?';
  if(asset.name!==LGW_FILE)what+='\n\nAchtung: '+asset.name+' ist nicht die Datei f\u00fcr dieses Board ('+LGW_FILE+').';
  if(!confirm(what+'\n\nDatei: '+asset.name+'\nDas Gateway startet nach dem Update neu.'))return;
  lock(true);
  setState('Starte Download ...',0);
  var body=new URLSearchParams();body.append('tag',rel.tag_name);body.append('file',asset.name);body.append('sha256',asset.digest||'');
  fetch('/ota?task=download',{method:'POST',body:body}).then(function(r){return r.json();}).then(function(d){
    if(d.ok){poll();}else{setState('Nicht m\u00f6glich: '+d.message,null,true);lock(false);}
  }).catch(function(e){setState('Gateway nicht erreichbar: '+e,null,true);lock(false);});
}
function load(){
  out.textContent='Lade Releases von GitHub ...';
  fetch(API,{headers:{'Accept':'application/vnd.github+json'}}).then(function(r){
    if(!r.ok)throw new Error(r.status===403?'GitHub-Abfragelimit erreicht, sp\u00e4ter erneut versuchen':'HTTP '+r.status);
    return r.json();
  }).then(function(list){
    function relTime(r){return Date.parse(r.published_at||r.created_at||'')||0;}
    function hasBin(r){return (r.assets||[]).some(function(a){return /\.bin$/.test(a.name);});}
    // betas only with firmware files (a pre-release without .bin can neither be downloaded nor installed)
    list=list.filter(function(r){return !r.draft&&TAG.test(r.tag_name)&&(!isBeta(r)||(betas.checked&&hasBin(r)));});
    list.sort(function(a,b){return relTime(b)-relTime(a);});
    out.textContent='';
    if(!list.length){out.textContent='Keine Releases gefunden.';return;}
    var newestStable=list.find(function(r){return !isBeta(r);});
    var t=el('table'),th=el('thead'),h=el('tr');
    ['Version','Typ','Datum \u25bc','Status','Download','Installieren'].forEach(function(x){h.appendChild(el('th',x,{style:'padding:4px 10px'}));});
    th.appendChild(h);t.appendChild(th);
    var tb=el('tbody');
    list.forEach(function(rel){
      var cmp=cmpVer(LGW_CURRENT,rel.tag_name),beta=isBeta(rel);
      var bins=(rel.assets||[]).filter(function(a){return /\.bin$/.test(a.name);});
      var tr=el('tr'),td;
      td=el('td',undefined,{style:'padding:4px 10px'});td.appendChild(el('a',rel.tag_name,{href:rel.html_url,target:'_blank',rel:'noopener'}));tr.appendChild(td);
      td=el('td',undefined,{style:'padding:4px 10px'});
      td.appendChild(el('span',beta?'Beta':(rel===newestStable?'Aktuell':'Stabil'),{'class':'badge '+(beta?'warn':'ok')}));tr.appendChild(td);
      tr.appendChild(el('td',(rel.published_at||rel.created_at||'').substring(0,10),{style:'padding:4px 10px'}));
      tr.appendChild(el('td',cmp<0?'neuer':cmp>0?'\u00e4lter':'installiert',{style:'padding:4px 10px'}));
      td=el('td',undefined,{style:'padding:4px 10px'});
      if(!bins.length){td.appendChild(el('span','keine .bin',{'class':'info'}));}
      bins.forEach(function(a){td.appendChild(el('a','\u2b07 '+a.name,{href:a.browser_download_url,target:'_blank',rel:'noopener'}));td.appendChild(el('br'));});
      tr.appendChild(td);
      td=el('td',undefined,{style:'padding:4px 10px'});
      var asset=bins.find(function(a){return a.name===LGW_FILE;});
      if(cmp===0){td.textContent='\u2013';}
      else if(!bins.length){td.textContent='\u2013';}
      else{
        var sel=null;
        if(!asset||bins.length>1){
          sel=el('select');
          bins.forEach(function(a){var o=el('option',a.name,{value:a.name});if(a.name===LGW_FILE)o.selected=true;sel.appendChild(o);});
          if(asset){sel.style.display='none';}
        }
        var b=el('button',cmp<0?'\u2b06 Per OTA installieren':'\u2b07 Downgrade',{type:'button','class':'otaBtn'});
        b.addEventListener('click',function(){
          var name=sel?sel.value:asset.name,a=bins.find(function(x){return x.name===name;});
          if(!a.digest){alert('GitHub nennt f\u00fcr '+a.name+' keine SHA-256-Pr\u00fcfsumme. Bitte herunterladen und \u00fcber \"Firmware-Datei hochladen\" installieren.');return;}
          install(rel,a,cmp);
        });
        if(sel)td.appendChild(sel);
        td.appendChild(b);
      }
      tr.appendChild(td);
      tb.appendChild(tr);
    });
    t.appendChild(tb);out.appendChild(t);
  }).catch(function(e){
    out.textContent='';
    out.appendChild(el('p','GitHub ist von diesem Browser aus nicht erreichbar ('+e.message+'). Die .bin-Datei kann auch von github.com geladen und \u00fcber \"Firmware-Datei hochladen\" installiert werden.',{style:'color:var(--err)'}));
  });
}
load();
// an update that is still running (page reloaded)
fetch('/ota?task=downloadstatus',{cache:'no-store'}).then(function(r){return r.json();}).then(function(d){
  if(d.state==='pending'||d.state==='downloading'||d.state==='done'){lock(true);poll();}
}).catch(function(){});
});
</script>)JS"));
    result += F("<div id='relDiv'><p class='info'>Bitte warten...</p></div></div>");
    result += F("<div class='card' style='margin-bottom:12px'>");
    result += F("<h2>&#128190; Firmware manuell flashen</h2>");
    result += F("<p class='info'>Heruntergeladene .bin-Datei direkt flashen: <a href='/update'>&#8594; Firmware-Datei hochladen</a></p></div>");
    result += GetBottom();
    m_webserver.sendContent(result);
    m_webserver.sendContent("");
  });

// -- /save ---------------------------------------------------------------
m_webserver.on("/save", HTTP_POST, [this]() {
  if (!IsAuthentified()) return;

  Settings *existing = new Settings();
  existing->Read(m_logger);

  Settings *settings = new Settings();
  bool gotUseWiFi   = false;
  bool gotRadioLock = false;

  // SCHRITT 1: Radio-Masken, DataRate, ToggleInterval
  const char* rateNames[] = {"17.241","9.579","8.842","6.631","4.800"};
  for (byte radioNbr = 1; radioNbr <= 5; radioNbr++) {
    String p = "Radio" + String(radioNbr);
    int mask = 0;
    for (int b = 0; b < 5; b++) {
      if (m_webserver.arg(p + "Rate" + String(b)) == "1") mask |= (1 << b);
    }
    settings->Add(p + "ToggleMask", String(mask));
    String fixedRate = "17.241";
    for (int b = 0; b < 5; b++) {
      if (mask & (1 << b)) { fixedRate = rateNames[b]; break; }
    }
    settings->Add(p + "DataRate", fixedRate);
    int activeBits = __builtin_popcount(mask);
    if (activeBits <= 1) {
      settings->Add(p + "ToggleInterval", "0");
    } else {
      String iv = m_webserver.arg(p + "ToggleInterval");
      if (iv.length() == 0 || iv == "0") iv = "30";
      settings->Add(p + "ToggleInterval", iv);
    }
  }

// SCHRITT 1b: RadioNType + RadioNFreq
for (byte radioNbr = 1; radioNbr <= 5; radioNbr++) {
  String p = "Radio" + String(radioNbr);
  
  String typeVal = m_webserver.arg(p + "Type");
  if (typeVal.length() == 0) {
    typeVal = existing->Get(p + "Type", radioNbr == 1 ? "RFM69" : "---");
  }
  settings->Add(p + "Type", typeVal);

  String freqVal = m_webserver.arg(p + "Freq");
  if (freqVal.length() == 0) {
    freqVal = existing->Get(p + "Freq", radioNbr == 1 ? "868310" : "");
  }
  settings->Add(p + "Freq", freqVal);
// SS-Pin nur für Radio 1-3
  if (radioNbr <= 3) {
    const int ssPinDefaults[3] = { 15, 2, 0 };
    String ssVal = m_webserver.arg(p + "SS");
    if (ssVal.length() == 0) {
      ssVal = existing->Get(p + "SS", String(ssPinDefaults[radioNbr - 1]));
    }
    settings->Add(p + "SS", ssVal);
  }
  }

  // SCHRITT 2: Passwoerter mit Fallback
  const char* pwKeys[] = {"ctPASS","ctPASS2","mqttPass","frontPass"};
  for (byte pk = 0; pk < 4; pk++) {
    String val = m_webserver.arg(pwKeys[pk]);
    if (m_webserver.hasArg(String(pwKeys[pk]) + "Clear")) {
      settings->Add(pwKeys[pk], "");               // checkbox "entfernen"
    } else {
      settings->Add(pwKeys[pk], val.length() > 0 ? val : existing->Get(pwKeys[pk], ""));   // empty = unchanged
    }
  }

  // SCHRITT 3: Alle anderen Form-Args
  for (byte i = 0; i < m_webserver.args(); i++) {
    String argName = m_webserver.argName(i);
    bool skip = false;

    // Passwort-Keys ueberspringen
    for (byte pk = 0; pk < 4 && !skip; pk++) {
      if (argName == pwKeys[pk] || argName == String(pwKeys[pk]) + "Clear") skip = true;
    }
    if (argName == "frontPass2") skip = true;

    // Radio-Keys ueberspringen
    for (byte rn = 1; rn <= 5 && !skip; rn++) {
      String p = "Radio" + String(rn);
      if (argName == p + "ToggleMask" ||
          argName == p + "DataRate"   ||
          argName == p + "ToggleInterval" ||
          argName == p + "Type"       ||
          argName == p + "Freq"       ||
          argName == p + "SS"         ||
          argName == p + "Mode"       ||
          argName == p + "PcaInterval") { skip = true; }
      for (int b = 0; b < 5 && !skip; b++) {
        if (argName == p + "Rate" + String(b)) skip = true;
      }
    }

    if (!skip) {
      settings->Add(argName, m_webserver.arg(i));
      if (argName == "UseWiFi")   gotUseWiFi   = true;
      if (argName == "RadioLock") gotRadioLock = true;
    }
  }
  if (!gotUseWiFi)   settings->Add("UseWiFi",   "false");
  if (!gotRadioLock) settings->Add("RadioLock", "false");

  // Validierung: frontPass2 aus HTTP-Request (nicht EEPROM)
  bool saveIt = true;
  String frontPass  = m_webserver.arg("frontPass");
  String frontPass2 = m_webserver.arg("frontPass2");
  if (frontPass.length() > 0 && !frontPass.equals(frontPass2)) {
    String c = GetTop();
    c += F("<div class='card'><h3 style='color:var(--err)'>&#10060; Fehler</h3>"
           "<p>Passw&ouml;rter stimmen nicht &uuml;berein</p></div>");
    c += GetBottom();
    m_webserver.send(200, "text/html", c);
    saveIt = false;
  }

  // Validierung: Hostname
  if (saveIt && m_webserver.hasArg("HostName")) {
    String hostname = m_webserver.arg("HostName");
    for (byte i = 0; i < hostname.length(); i++) {
      char ch = (char)hostname[i];
      if (!((ch>='0'&&ch<='9')||(ch>='a'&&ch<='z')||(ch>='A'&&ch<='Z')||ch=='-'||ch=='_')) {
        saveIt = false;
        String c = GetTop();
        c += F("<div class='card'><h3 style='color:var(--err)'>&#10060; Fehler</h3>"
               "<p>Erlaubte Zeichen: 0-9, a-z, A-Z, - und _</p></div>");
        c += GetBottom();
        m_webserver.send(200, "text/html", c);
        break;
      }
    }
  }

  if (saveIt) {
    String info = settings->Write();
    m_webserver.send(200, "text/html", GetRedirectToRoot("Einstellungen gespeichert<br>" + info));
    delay(1000); ESP.restart();
  }
});

// -- /save_wlan ----------------------------------------------------------
m_webserver.on("/save_wlan", HTTP_POST, [this]() {
  if (!IsAuthentified()) return;

  // Passwort-Validierung
  String fp  = m_webserver.arg("frontPass");
  String fp2 = m_webserver.arg("frontPass2");
  if (fp.length() > 0 && !fp.equals(fp2)) {
    m_webserver.send(200, "text/html", GetTop() +
      F("<div class='card'><h3 style='color:var(--err)'>&#10060; Passw&ouml;rter stimmen nicht &uuml;berein</h3></div>") +
      GetBottom());
    return;
  }

  const char* keys[] = {"ctSSID","ctPASS","ctSSID2","ctPASS2",
                         "Timeout1","Timeout2","frontPass","UseWiFi","UseMDNS","HostName","StartupDelay",
                         "staticIP","staticMask","staticGW"};
  String info = SaveSelectedKeys(keys, 14, true);
  m_webserver.send(200, "text/html", GetRedirectToRoot("WLAN gespeichert<br>" + info));
  delay(1000); ESP.restart();
});

// -- /save_mqtt ----------------------------------------------------------
m_webserver.on("/save_mqtt", HTTP_POST, [this]() {
  if (!IsAuthentified()) return;
  const char* keys[] = {"serverIpMqtt","serverPortMqtt","mqttUser","mqttPass",
                         "topic","pubInt","ext1","ext2","ext3","haDiscovery"};
  String info = SaveSelectedKeys(keys, 10, false);
  m_webserver.send(200, "text/html", GetTop() +
    F("<div class='card'><h3 style='color:var(--ok)'>&#10003; MQTT gespeichert</h3><p>") +
    info + F("</p><p><a href='/setup'>&#8592; Zur&uuml;ck</a></p></div>") + GetBottom());
});

// -- /save_radios ---------------------------------------------------------
m_webserver.on("/save_radios", HTTP_POST, [this]() {
  if (!IsAuthentified()) return;

  Settings *existing = new Settings();
  existing->Read(m_logger);
  Settings *merged = new Settings(*existing);

  // RadioLock
  String radioLockVal = m_webserver.hasArg("RadioLock") ? "true" : "false";
  merged->Add("RadioLock", radioLockVal);
  if (m_webserver.hasArg("initCommands")) {
    String cmds = m_webserver.arg("initCommands");
    cmds.trim();
    merged->Add("initCommands", cmds);
  }

  const char* rateNames[] = {"17.241","9.579","8.842","6.631","4.800"};
  for (byte radioNbr = 1; radioNbr <= 5; radioNbr++) {
    String p = "Radio" + String(radioNbr);

    String typeVal = m_webserver.arg(p + "Type");
    if (typeVal.length() == 0) {
      typeVal = existing->Get(p + "Type", radioNbr == 1 ? "RFM69" : "---");
    }
    merged->Add(p + "Type", typeVal);

    String freqVal = m_webserver.arg(p + "Freq");
    if (freqVal.length() == 0) {
      freqVal = existing->Get(p + "Freq", radioNbr == 1 ? "868310" : "");
    }
    merged->Add(p + "Freq", freqVal);

    String modeVal = m_webserver.arg(p + "Mode");
    if (modeVal != "ec3000" && modeVal != "pca301") modeVal = "lacrosse";
    merged->Add(p + "Mode", modeVal);
    String pcaIvVal = m_webserver.arg(p + "PcaInterval");
    if (pcaIvVal.toInt() <= 0) pcaIvVal = "60";
    merged->Add(p + "PcaInterval", pcaIvVal);

    // SS-Pin nur für Radio 1-3
    if (radioNbr <= 3) {
      const int ssPinDefaults[3] = { 15, 2, 0 };
      String ssVal = m_webserver.arg(p + "SS");
      if (ssVal.length() == 0) {
        ssVal = existing->Get(p + "SS", String(ssPinDefaults[radioNbr - 1]));
      }
      merged->Add(p + "SS", ssVal);
    }

    int mask = 0;
    for (int b = 0; b < 5; b++) {
      if (m_webserver.arg(p + "Rate" + String(b)) == "1") mask |= (1 << b);
    }

    if (mask == 0) {
      mask = existing->GetInt(p + "ToggleMask", radioNbr == 1 ? 1 : 0);
    }
    merged->Add(p + "ToggleMask", String(mask));

    String fixedRate = "17.241";
    for (int b = 0; b < 5; b++) {
      if (mask & (1 << b)) { fixedRate = rateNames[b]; break; }
    }
    merged->Add(p + "DataRate", fixedRate);

    int activeBits = __builtin_popcount(mask);
    if (activeBits <= 1) {
      merged->Add(p + "ToggleInterval", "0");
    } else {
      String iv = m_webserver.arg(p + "ToggleInterval");
      if (iv.length() == 0 || iv == "0") iv = "30";
      merged->Add(p + "ToggleInterval", iv);
    }
  }

  delete existing;

  String info = merged->Write();

  delete merged;

  m_webserver.send(200, "text/html", GetTop() +
    F("<div class='card'><h3 style='color:var(--ok)'>&#10003; Radio-Einstellungen gespeichert</h3><p>") +
    info + F("</p></div>") + GetBottom());
  delay(1000);
  ESP.restart();
});

// -- /save_net -----------------------------------------------------------
m_webserver.on("/save_net", HTTP_POST, [this]() {
  if (!IsAuthentified()) return;
  String hn = m_webserver.arg("HostName");
  for (byte i = 0; i < hn.length(); i++) {
    char ch = (char)hn[i];
    if (!((ch>='0'&&ch<='9')||(ch>='a'&&ch<='z')||(ch>='A'&&ch<='Z')||ch=='-'||ch=='_')) {
      m_webserver.send(200, "text/html", GetTop() +
        F("<div class='card'><h3 style='color:var(--err)'>&#10060; Hostname ungueltig</h3>"
          "<p>Erlaubte Zeichen: 0-9, a-z, A-Z, - und _</p>"
          "<p><a href='/setup'>&#8592; Zur&uuml;ck</a></p></div>") + GetBottom());
      return;
    }
  }
  const char* keys[] = {"staticIP","staticMask","staticGW","HostName","StartupDelay"};
  String info = SaveSelectedKeys(keys, 5, true);
  m_webserver.send(200, "text/html", GetRedirectToRoot("Netzwerk gespeichert<br>" + info));
  delay(1000); ESP.restart();
});

// -- /save_sensors --------------------------------------------------------
m_webserver.on("/save_sensors", HTTP_POST, [this]() {
  if (!IsAuthentified()) return;
  const char* keys[] = {"ISID","ISIV","Altitude","CorrT","CorrH"};
  String info = SaveSelectedKeys(keys, 5, false);
  m_webserver.send(200, "text/html", GetTop() +
    F("<div class='card'><h3 style='color:var(--ok)'>&#10003; Sensoren gespeichert</h3><p>") +
    info + F("</p><p><a href='/setup'>&#8592; Zur&uuml;ck</a></p></div>") + GetBottom());
});

// -- /save_ports ----------------------------------------------------------
m_webserver.on("/save_ports", HTTP_POST, [this]() {
  if (!IsAuthentified()) return;
  const char* keys[] = {"DataPort1","DataPort2","DataPort3",
                         "SerialBridgePort","SerialBridgeBaud",
                         "SerialBridge2Port","SerialBridge2Baud",
                         "SSBridgePort","SSBridgeBaud","IsNextion","AddUnits"};
  String info = SaveSelectedKeys(keys, 11, false);
  m_webserver.send(200, "text/html", GetTop() +
    F("<div class='card'><h3 style='color:var(--ok)'>&#10003; Ports gespeichert</h3><p>") +
    info + F("</p><p><a href='/setup'>&#8592; Zur&uuml;ck</a></p></div>") + GetBottom());
});

// -- /save_rfm95 ----------------------------------------------------------
m_webserver.on("/save_rfm95", HTTP_POST, [this]() {
  if (!IsAuthentified()) return;
  const char* keys[] = {"SF95","BW95"};
  String info = SaveSelectedKeys(keys, 2, false);
  m_webserver.send(200, "text/html", GetTop() +
    F("<div class='card'><h3 style='color:var(--ok)'>&#10003; RFM95 gespeichert</h3><p>") +
    info + F("</p><p><a href='/setup'>&#8592; Zur&uuml;ck</a></p></div>") + GetBottom());
});

// -- /save_lgw ------------------------------------------------------------
m_webserver.on("/save_lgw", HTTP_POST, [this]() {
  if (!IsAuthentified()) return;
  const char* keys[] = {"lgwMode","lgwChannel","lgwFreq","lgwPower","lgwDataRate",
                         "lgwRssiThreshold","lgwEncryptKey","lgwWatchdog"};
  String info = SaveSelectedKeys(keys, 8, false);
  m_webserver.send(200, "text/html", GetTop() +
    F("<div class='card'><h3 style='color:var(--ok)'>&#10003; LGW-Betrieb gespeichert</h3><p>") +
    info + F("</p><p><a href='/setup'>&#8592; Zur&uuml;ck</a></p></div>") + GetBottom());
});

// -- /save_send -----------------------------------------------------------
m_webserver.on("/save_send", HTTP_POST, [this]() {
  if (!IsAuthentified()) return;
  const char* keys[] = {"SendMode","SendRetries","SendHumidity","SendBatteryBeep",
                         "AsDataFull","ToggleLed"};
  String info = SaveSelectedKeys(keys, 6, false);
  m_webserver.send(200, "text/html", GetTop() +
    F("<div class='card'><h3 style='color:var(--ok)'>&#10003; Sende-Verhalten gespeichert</h3><p>") +
    info + F("</p><p><a href='/setup'>&#8592; Zur&uuml;ck</a></p></div>") + GetBottom());
});

// -- /save_options ---------------------------------------------------------
m_webserver.on("/save_options", HTTP_POST, [this]() {
  if (!IsAuthentified()) return;
  const char* keys[] = {"UseWiFi","UseMDNS","SendAnalog","UAnalog1023","PRD","debug"};
  String info = SaveSelectedKeys(keys, 6, false);
  DebugHelper::setEnabled(m_webserver.arg("debug") == "true");

  m_webserver.send(200, "text/html", GetTop() +
    F("<div class='card'><h3 style='color:var(--ok)'>&#10003; Optionen gespeichert</h3><p>") +
    info + F("</p><p><a href='/setup'>&#8592; Zur&uuml;ck</a></p></div>") + GetBottom());
});

// -- /save_mcp -------------------------------------------------------------
m_webserver.on("/save_mcp", HTTP_POST, [this]() {
  if (!IsAuthentified()) return;
  const char* keys[] = {"IO0","IO1","IO2","IO3","IO4","IO5","IO6","IO7"};
  String info = SaveSelectedKeys(keys, 8, false);
  m_webserver.send(200, "text/html", GetTop() +
    F("<div class='card'><h3 style='color:var(--ok)'>&#10003; MCP23008 gespeichert</h3><p>") +
    info + F("</p><p><a href='/setup'>&#8592; Zur&uuml;ck</a></p></div>") + GetBottom());
});

// -- /save_oled ------------------------------------------------------------
m_webserver.on("/save_oled", HTTP_POST, [this]() {
  if (!IsAuthentified()) return;
  const char* keys[] = {"oledStart","oledMode","oled13"};
  String info = SaveSelectedKeys(keys, 3, false);
  m_webserver.send(200, "text/html", GetTop() +
    F("<div class='card'><h3 style='color:var(--ok)'>&#10003; OLED gespeichert</h3><p>") +
    info + F("</p><p><a href='/setup'>&#8592; Zur&uuml;ck</a></p></div>") + GetBottom());
});

// -- /save_ec3000 ----------------------------------------------------------
m_webserver.on("/save_ec3000", HTTP_POST, [this]() {
  if (!IsAuthentified()) return;
  const char* keys[] = {"ec3000Names","ec3000OnlyKnown","ec3000Afc"};
  String info = SaveSelectedKeys(keys, 3, true);
  m_webserver.send(200, "text/html", GetRedirectToRoot("EC3000 gespeichert<br>" + info));
  delay(1000); ESP.restart();
});

// -- /save_lacrosse --------------------------------------------------------
m_webserver.on("/save_lacrosse", HTTP_POST, [this]() {
  if (!IsAuthentified()) return;
  const char* keys[] = {"lacrosseNames","lacrosseNameTopics","lacrosseMap"};
  String info = SaveSelectedKeys(keys, 3, true);
  m_webserver.send(200, "text/html", GetRedirectToRoot("LaCrosse gespeichert<br>" + info));
  delay(1000); ESP.restart();
});

// -- /save_misc ------------------------------------------------------------
m_webserver.on("/save_misc", HTTP_POST, [this]() {
  if (!IsAuthentified()) return;
  const char* keys[] = {"KVInterval","KVIdentity","otaServer","otaPort","otaURL",
                         "PCA301Plugs","Flags"};
  String info = SaveSelectedKeys(keys, 7, false);
  m_webserver.send(200, "text/html", GetTop() +
    F("<div class='card'><h3 style='color:var(--ok)'>&#10003; Weitere Einstellungen gespeichert</h3><p>") +
    info + F("</p><p><a href='/setup'>&#8592; Zur&uuml;ck</a></p></div>") + GetBottom());
});

// -- /wlan_scan  (AJAX - liefert HTML-Fragment) ------------------------------
m_webserver.on("/wlan_scan", HTTP_GET, [this]() {
  if (!IsAuthentified()) return;
  int n = WiFi.scanNetworks();
  String html;

  if (n == 0) {
    html = F("<p class='info'>Keine Netzwerke gefunden.</p>");
  } else {
    html = F("<style>"
    ".wifi-item{display:flex;justify-content:space-between;align-items:center;"
      "padding:7px 10px;cursor:pointer;border-radius:5px;margin-bottom:3px;"
      "background:var(--bg2);border:1px solid var(--div);transition:background .15s}"
    ".wifi-item:hover{background:var(--card);border-color:var(--pri)}"
    ".wifi-item.selected{background:rgba(3,169,244,.18);border-color:var(--pri)}"
    ".wifi-rssi{font-size:.8rem;color:var(--txt2)}"
    "</style>");
    html += F("<ul style='list-style:none;padding:0;margin:8px 0'>");

    for (int i = 0; i < n; i++) {
      int rssi = WiFi.RSSI(i);
      int bars = (rssi >= -60) ? 4 : (rssi >= -70) ? 3 : (rssi >= -80) ? 2 : 1;
      bool sec = (WiFi.encryptionType(i) != ENC_TYPE_NONE);

      String ssid = WiFi.SSID(i);

      String safeAttr = ssid;
      safeAttr.replace("&",  "&amp;");
      safeAttr.replace("\"", "&quot;");
      safeAttr.replace("'",  "&#39;");
      safeAttr.replace("<",  "&lt;");
      safeAttr.replace(">",  "&gt;");

      String safeText = ssid;
      safeText.replace("&", "&amp;");
      safeText.replace("<", "&lt;");
      safeText.replace(">", "&gt;");

      String barStr;
      for (int b = 0; b < 4; b++) {
        barStr += (b < bars) ? F("&#9608;") : F("&#9617;");
      }

      html += F("<li class='wifi-item' data-ssid=\"");
      html += safeAttr;
      html += F("\" onclick=\"document.querySelectorAll('.wifi-item').forEach(function(e){e.classList.remove('selected')});");
      html += F("this.classList.add('selected');");
      html += F("document.querySelector('[name=ctSSID]').value=this.dataset.ssid\">");

      html += F("<span>");
      html += safeText;
      if (sec) html += F(" &#x1F512;");
      html += F("</span><span class='wifi-rssi'>");
      html += barStr;
      html += ' ';
      html += String(rssi);
      html += F(" dBm</span></li>");
    }

    html += F("</ul>");
  }

  m_webserver.send(200, "text/html", html);
});

// -- /setup ------------------------------------------------------------------
m_webserver.on("/setup", [this]() {
  if (!IsAuthentified()) return;
  Settings *settings = new Settings();
  settings->Read(m_logger);
  m_webserver.setContentLength(CONTENT_LENGTH_UNKNOWN);
  m_webserver.send(200, "text/html", "");
  m_webserver.sendContent(GetTop("Einstellungen") + GetNavigation());
  m_webserver.sendContent(FPSTR(SETUP_TABS));

  // -- WLAN-Karte mit WiFi-Scan --------------------------------------------
  String data;
  data += F("<div class='card' style='margin-bottom:12px' data-tab='net'>");
  data += F("<h2>&#128225; WLAN-Einstellungen</h2>");
  data += F("<div style='display:flex;align-items:center;gap:10px;margin-bottom:8px'>");
  data += F("<strong>Verf&uuml;gbare Netzwerke:</strong>");
  data += F("<button type='button' style='font-size:.82rem;padding:5px 12px;background:#eee;"
            "color:#333;border:none;border-radius:5px;cursor:pointer' "
            "onclick=\"var d=document.getElementById('scanDiv');"
            "d.innerHTML='<p class=\\'info\\'>Suche l&auml;uft ...</p>';"
            "fetch('/wlan_scan').then(r=>r.text()).then(h=>{d.innerHTML=h})\">"
            "&#x21BA; Netzwerke scannen</button></div>");
  data += F("<div id='scanDiv'><p class='info'>Klicke auf 'Netzwerke scannen' um verf&uuml;gbare SSIDs zu laden.</p></div>");
  data += F("<form method='post' action='/save_wlan' data-tab='net'>");
  data += F("<table>");
  data += F("<tr><td></td><td>");
  data += F("<label style='display:block;font-size:.8rem;color:var(--txt);font-weight:500;margin-bottom:2px'>WLAN-Name (SSID)</label>");
  data += F("<input name='ctSSID' size='30' maxlength='32' placeholder='SSID' value='");
  data += settings->Get("ctSSID", "");
  data += F("'><br>");
  data += F("<label style='display:block;font-size:.8rem;color:var(--txt);font-weight:500;margin-top:4px;margin-bottom:2px'>WLAN-Passwort</label>");
  data += pwInput(settings, "ctPASS", 30, 63, "Passwort");
  data += pwToggleBtn("ctPASS");
  // SSID 2, its password and the two timeouts were stored but never used by the firmware: not shown any more
  data += F("</td></tr>");
  data += F("<tr><td></td><td>");
  data += F("<label style='display:block;font-size:.8rem;color:var(--txt);font-weight:500;margin-bottom:2px'>Frontend-Passwort:</label>");
  data += pwInput(settings, "frontPass", 24, 60, "");
  data += pwToggleBtn("frontPass");
  data += pwClearBox(settings, "frontPass");
  data += F("<br><label style='display:block;font-size:.8rem;color:var(--txt);font-weight:500;margin-top:4px;margin-bottom:2px'>Wiederholen:</label>");
  data += F("<input name='frontPass2' type='password' size='24' maxlength='60' value=''>");
  data += pwToggleBtn("frontPass2");
  data += F(" <span class='info'>(leer = kein Login)</span></td></tr>");
  data += F("</table>");
  data += F("<br><input type='submit' value='&#128190; WLAN speichern &amp; neu starten'>");
  data += F("</form></div>");
  m_webserver.sendContent(data); data = "";

    // -- MQTT --
    data += F("<form method='post' action='/save_mqtt' data-tab='net'>");
    data += F("<div class='card' style='margin-bottom:12px'>");
    data += F("<h2>&#128225; MQTT-Einstellungen</h2><table>");
    data += F("<tr><td></td><td>");
    data += F("<label style='display:block;font-size:.8rem;color:var(--txt);font-weight:500;margin-bottom:2px'>IP-Adresse:</label>");
    data += F("<input name='serverIpMqtt' size='24' maxlength='15' value='"); data += settings->Get("serverIpMqtt", ""); data += F("'>");
    data += F(" <label style='display:inline;font-size:.8rem;font-weight:500'>Port:</label> <input name='serverPortMqtt' size='8' maxlength='5' value='"); data += settings->Get("serverPortMqtt", "1883"); data += F("'></td></tr>");
    data += F("<tr><td></td><td>");
    data += F("<label style='display:block;font-size:.8rem;color:var(--txt);font-weight:500;margin-bottom:2px'>Benutzername</label>");
    data += F("<input name='mqttUser' size='36' maxlength='32' placeholder='Benutzername' value='"); data += settings->Get("mqttUser", ""); data += F("'>");
    data += F("<br>");
    data += F("<label style='display:block;font-size:.8rem;color:var(--txt);font-weight:500;margin-top:4px;margin-bottom:2px'>Passwort</label>");
    data += pwInput(settings, "mqttPass", 36, 63, "Passwort");
    data += pwToggleBtn("mqttPass");
    data += pwClearBox(settings, "mqttPass");
    data += F("</td></tr>");
    data += F("<tr><td><label>MQTT Intervall/Topic:</label></td><td>");
    data += F("Intervall (s): <input name='pubInt' size='5' maxlength='5' value='"); data += settings->Get("pubInt", "20"); data += F("'>");
    data += F(" Topic: <input name='topic' size='24' maxlength='63' value='"); data += settings->Get("topic", "LGW"); data += F("'>");
    data += F("</td></tr>");   // Ext1..3 were stored but never used
    data += F("<tr><td><label>Home Assistant:</label></td><td>");
    data += F("<input type='checkbox' name='haDiscovery' value='true'");
    data += settings->GetBool("haDiscovery", true) ? F(" checked") : F("");
    data += F("> MQTT-Discovery senden <span class='info'>(LaCrosse-Sensoren und EC3000 erscheinen automatisch als Ger&auml;te, Neustart n&ouml;tig)</span></td></tr>");
    data += F("</table>");
    data += F("<br><input type='submit' value='&#128190; MQTT speichern'>");
    data += F("</div></form>");
    m_webserver.sendContent(data); data = "";

    // -- LaCrosse --
    data += F("<form method='post' action='/save_lacrosse' data-tab='radio'>");
    data += F("<div class='card' style='margin-bottom:12px'>");
    data += F("<h2>&#127777; LaCrosse-Sensoren</h2>");
    data += F("<p class='info'>Namen f&uuml;r die IDs, getrennt mit Komma, z.&nbsp;B. <code>1A=Wohnzimmer, 2B=Keller</code>. ");
    data += F("Die Namen erscheinen in Home Assistant und auf der Live-Seite. Nach einem Batteriewechsel hat der Sensor eine neue ID. Einfacher: auf der <a href='/'>Live-Seite</a> mit &#9998; neben dem Sensor.</p><table>");
    data += F("<tr><td><label>Namen:</label></td><td>");
    data += F("<input name='lacrosseNames' size='60' maxlength='400' value='"); { String names = settings->Get("lacrosseNames", ""); names.replace("'", "&#39;"); data += names; } data += F("'></td></tr>");
    data += F("<tr><td></td><td><input type='checkbox' name='lacrosseNameTopics' value='true'");
    data += settings->GetBool("lacrosseNameTopics", false) ? F(" checked") : F("");
    data += F("> Name statt ID im MQTT-Topic <span class='info'>(<code>&lt;topic&gt;/Wohnzimmer/temp</code> statt <code>&lt;topic&gt;/1A/temp</code>, Leerzeichen werden zu _)</span></td></tr>");
    data += F("<tr><td><label>Batteriewechsel:</label></td><td>");
    data += F("<input name='lacrosseMap' size='60' maxlength='120' value='"); { String map = settings->Get("lacrosseMap", ""); map.replace("'", "&#39;"); data += map; } data += F("'>");
    data += F("<br><span class='info'>Neue ID = alte ID, z.&nbsp;B. <code>3C=1A</code>. Wird mit &bdquo;Batterie gewechselt&ldquo; auf der <a href='/'>Live-Seite</a> automatisch eingetragen.</span></td></tr>");
    data += F("</table>");
    data += F("<br><input type='submit' value='&#128190; LaCrosse speichern &amp; neu starten'>");
    data += F("</div></form>");
    m_webserver.sendContent(data); data = "";

    // -- EC3000 --
    data += F("<form method='post' action='/save_ec3000' data-tab='radio'>");
    data += F("<div class='card' style='margin-bottom:12px'>");
    data += F("<h2>&#128268; EC3000 Energiez&auml;hler</h2>");
    data += F("<p class='info'>Namen f&uuml;r die IDs, getrennt mit Komma, z.&nbsp;B. <code>BA3D=Waschmaschine, BF2C=Trockner</code>. ");
    data += F("Die Namen erscheinen in Home Assistant und auf der Live-Seite, dort gehen sie auch mit &#9998; zu &auml;ndern.</p><table>");
    data += F("<tr><td><label>Namen:</label></td><td>");
    data += F("<input name='ec3000Names' size='60' maxlength='600' value='"); { String names = settings->Get("ec3000Names", ""); names.replace("'", "&#39;"); data += names; } data += F("'></td></tr>");
    data += F("<tr><td></td><td><input type='checkbox' name='ec3000OnlyKnown' value='true'");
    data += settings->GetBool("ec3000OnlyKnown", false) ? F(" checked") : F("");
    data += F("> Nur diese IDs verwenden <span class='info'>(Whitelist f&uuml;r MQTT und Live-Seite, FHEM bekommt weiter alle)</span></td></tr>");
    data += F("<tr><td></td><td><input type='checkbox' name='ec3000Afc' value='true'");
    data += settings->GetBool("ec3000Afc", false) ? F(" checked") : F("");
    data += F("> Automatische Frequenzkorrektur (AFC) <span class='info'>(Test: hilft evtl. bei Steckdosen mit schlechtem Empfang, mit RSSI und Verworfen-Z&auml;hler auf der Live-Seite vergleichen)</span></td></tr>");
    data += F("</table>");
    data += F("<br><input type='submit' value='&#128190; EC3000 speichern &amp; neu starten'>");
    data += F("</div></form>");
    m_webserver.sendContent(data); data = "";

    // -- Netzwerk (statisch) --
    data += F("<form method='post' action='/save_net' data-tab='net'>");
    data += F("<div class='card' style='margin-bottom:12px'>");
    data += F("<h2>&#127760; Netzwerk (statisch)</h2>");
    data += F("<p class='info'>Wenn IP, Maske oder Gateway leer, wird DHCP verwendet.</p><table>");
    data += F("<tr><td></td><td>");
    data += F("<label style='display:block;font-size:.8rem;color:#888;margin-bottom:2px'>IP-Adresse</label>");
    data += F("<input name='staticIP' size='24' maxlength='15' placeholder='IP-Adresse' value='"); data += settings->Get("staticIP", ""); data += F("'>");
    data += F(" ");
    data += F("<label style='display:block;font-size:.8rem;color:#888;margin-bottom:2px'>Subnetzmaske</label>");
    data += F("<input name='staticMask' size='24' maxlength='15' placeholder='Subnetzmaske' value='"); data += settings->Get("staticMask", ""); data += F("'>");
    data += F(" ");
    data += F("<label style='display:block;font-size:.8rem;color:#888;margin-bottom:2px'>Gateway</label>");
    data += F("<input name='staticGW' size='24' maxlength='15' placeholder='Gateway' value='"); data += settings->Get("staticGW", ""); data += F("'></td></tr>");
    data += F("<tr><td></td><td>");
    data += F("<label style='display:block;font-size:.8rem;color:#888;margin-bottom:2px'>Hostname</label>");
    data += F("<input name='HostName' size='24' maxlength='63' placeholder='Hostname' value='"); data += settings->Get("HostName", "LaCrosseGatewayMQTT"); data += F("'>");
    data += F(" ");
    data += F("<label style='display:block;font-size:.8rem;color:#888;margin-bottom:2px'>Startup-Delay (s)</label>");
    data += F("<input name='StartupDelay' size='5' maxlength='4' placeholder='Delay (s)' value='"); data += settings->Get("StartupDelay", "0"); data += F("'></td></tr>");
    data += F("</table>");
    data += F("<br><input type='submit' value='&#128190; Netzwerk speichern &amp; neu starten'>");
    data += F("</div></form>");
    m_webserver.sendContent(data); data = "";

    // -- Interne Sensoren --
    data += F("<form method='post' action='/save_sensors' data-tab='dev'"); data += Hw(HW_SENSORS); data += F(">");
    data += F("<div class='card' style='margin-bottom:12px'>");
    data += F("<h2>&#127909; Interne Sensoren</h2><table>");
    data += F("<tr><td><label>Sensoren:</label></td><td>");
    data += F("ID: <input name='ISID' size='5' maxlength='4' value='"); data += settings->Get("ISID", "0"); data += F("'>");
    data += F(" Intervall: <input name='ISIV' size='5' maxlength='5' value='"); data += settings->Get("ISIV", "10"); data += F("'>");
    data += F(" Hoehe: <input name='Altitude' size='5' maxlength='4' value='"); data += settings->Get("Altitude", "0"); data += F("'>");
    data += F(" T-Korr: <input name='CorrT' size='5' maxlength='5' value='"); data += settings->Get("CorrT", "0"); data += F("'>");
    data += F(" H-Korr: <input name='CorrH' size='5' maxlength='5' value='"); data += settings->Get("CorrH", "0"); data += F("'></td></tr>");
    data += F("</table>");
    data += F("<br><input type='submit' value='&#128190; Sensoren speichern'>");
    data += F("</div></form>");
    m_webserver.sendContent(data); data = "";

    // -- Ports & Serial Bridges --
    data += F("<form method='post' action='/save_ports' data-tab='net'>");
    data += F("<div class='card' style='margin-bottom:12px'>");
    data += F("<h2>&#128268; Ports &amp; Serial Bridges</h2><table>");
    data += F("<tr><td><label>Daten-Ports:</label></td><td>");
    data += F("<input name='DataPort1' maxlength='5' size='8' value='"); data += settings->Get("DataPort1", "81"); data += F("'>&nbsp;");
    data += F("<input name='DataPort2' maxlength='5' size='8' value='"); data += settings->Get("DataPort2", ""); data += F("'>&nbsp;");
    data += F("<input name='DataPort3' maxlength='5' size='8' value='"); data += settings->Get("DataPort3", ""); data += F("'></td></tr>");
    data += F("<tr><td><label>Serial Bridge 1:</label></td><td>");
    data += F("Port: <input name='SerialBridgePort' maxlength='5' size='8' value='"); data += settings->Get("SerialBridgePort", ""); data += F("'>");
    data += F(" Baud: <input name='SerialBridgeBaud' maxlength='6' size='8' value='"); data += settings->Get("SerialBridgeBaud", "57600"); data += F("'></td></tr>");
    data += F("<tr><td><label>Serial Bridge 2:</label></td><td>");
    data += F("Port: <input name='SerialBridge2Port' maxlength='5' size='8' value='"); data += settings->Get("SerialBridge2Port", ""); data += F("'>");
    data += F(" Baud: <input name='SerialBridge2Baud' maxlength='6' size='8' value='"); data += settings->Get("SerialBridge2Baud", "57600"); data += F("'></td></tr>");
    data += F("<tr><td><label>Soft Serial Bridge:</label></td><td>");
    data += F("Port: <input name='SSBridgePort' maxlength='5' size='8' value='"); data += settings->Get("SSBridgePort", ""); data += F("'>");
    data += F(" Baud: <input name='SSBridgeBaud' maxlength='6' size='8' value='"); data += settings->Get("SSBridgeBaud", "9600"); data += F("'>&nbsp;");
    data += F("<input name='IsNextion' type='checkbox' value='true' "); data += settings->Get("IsNextion", "") == "true" ? "checked" : ""; data += F("> Nextion&nbsp;");
    data += F("<input name='AddUnits' type='checkbox' value='true' "); data += settings->Get("AddUnits", "") == "true" ? "checked" : ""; data += F("> Einheiten");
    data += F("</td></tr></table>");
    data += F("<br><input type='submit' value='&#128190; Ports speichern'>");
    data += F("</div></form>");
    m_webserver.sendContent(data); data = "";

    // -- RFM95 --
    data += F("<form method='post' action='/save_rfm95' data-tab='radio'"); data += Hw(HW_RFM95); data += F(">");
    data += F("<div class='card' style='margin-bottom:12px'>");
    data += F("<h2>&#128225; RFM95</h2><table><tr><td><label>RFM95:</label></td><td>");
    data += F("SF: <select name='SF95' style='width:70px'>");
    String sfValue = settings->Get("SF95", "SF7");
    data += GetOption("SF6",  sfValue); data += GetOption("SF7",  sfValue); data += GetOption("SF8",  sfValue);
    data += GetOption("SF9",  sfValue); data += GetOption("SF10", sfValue); data += GetOption("SF11", sfValue);
    data += GetOption("SF12", sfValue);
    data += F("</select>&nbsp;BW: <select name='BW95' style='width:70px'>");
    String bwValue = settings->Get("BW95", "125");
    data += GetOption("7.8",   bwValue); data += GetOption("10.4",  bwValue); data += GetOption("15.6",  bwValue);
    data += GetOption("20.8",  bwValue); data += GetOption("31.25", bwValue); data += GetOption("41.7",  bwValue);
    data += GetOption("62.6",  bwValue); data += GetOption("125",   bwValue); data += GetOption("250",   bwValue);
    data += GetOption("500",   bwValue);
    data += F("</select></td></tr></table>");
    data += F("<br><input type='submit' value='&#128190; RFM95 speichern'>");
    data += F("</div></form>");
    m_webserver.sendContent(data); data = "";

    // -- Radio #1 ... #5 --
    data += F("<form method='post' action='/save_radios' data-tab='radio'>");
    m_webserver.sendContent(data); data = "";
    for (byte radioNbr = 1; radioNbr <= 5; radioNbr++) {
      data += BuildRadioCard(settings, radioNbr);
      m_webserver.sendContent(data); data = "";
    }
    data += F("<div class='card' style='margin-bottom:12px'>");
    data += F("<h2>&#128274; Radio-Schutz</h2><table><tr><td>");
    data += F("<input name='RadioLock' type='checkbox' value='true' ");
    data += settings->GetBool("RadioLock") ? "checked" : "";
    data += F("> RadioLock (FHEM darf Radio-Einstellungen nicht &uuml;berschreiben)</td></tr></table>");
    data += F("<h2>&#9654; Startbefehle</h2><table><tr><td>");
    data += F("<input name='initCommands' size='60' maxlength='200' value='"); { String c = settings->Get("initCommands", ""); c.replace("'", "&#39;"); data += c; } data += F("'>");
    data += F("<br><span class='info'>Wie das FHEM-Attribut <code>initCommands</code>, wird nach jedem Start ausgef&uuml;hrt, ");
    data += F("z.&nbsp;B. <code>20000#3r 3,868950,60i</code>. Leer lassen, wenn FHEM die Befehle schickt oder die Betriebsart oben reicht.</span></td></tr></table>");
    data += F("<br><input type='submit' value='&#128190; Radios speichern'>");
    data += F("</div></form>");
    m_webserver.sendContent(data); data = "";

    // -- LGW-Betrieb --
    data += F("<form method='post' action='/save_lgw' data-tab='radio'>");
    data += F("<div class='card' style='margin-bottom:12px'>");
    data += F("<h2>&#128268; LGW-Betrieb (RFM69 / LaCrosse)</h2>");
    data += F("<p class='info'>Diese Einstellungen entsprechen den FHEM-Attributen des LaCrosseGateway-Moduls.</p><table>");
    data += F("<tr><td><label>Modus:</label></td><td><select name='lgwMode'>");
    String lgwMode = settings->Get("lgwMode", "0");
    data += GetOption("0", lgwMode); data += GetOption("1", lgwMode); data += GetOption("2", lgwMode);
    data += F("</select> <span class='info'>0=normal, 1=PCA301, 2=EM</span></td></tr>");
    data += F("<tr><td><label>Kanal:</label></td><td><input name='lgwChannel' size='5' maxlength='3' value='"); data += settings->Get("lgwChannel", "0"); data += F("'></td></tr>");
    data += F("<tr><td><label>RFM-Frequenz (kHz):</label></td><td><input name='lgwFreq' size='12' maxlength='10' value='"); data += settings->Get("lgwFreq", "868300"); data += F("'></td></tr>");
    data += F("<tr><td><label>Sendeleistung (dBm):</label></td><td><select name='lgwPower'>");
    String lgwPwr = settings->Get("lgwPower", "10");
    for (int p = 0; p <= 20; p += 2) data += GetOption(String(p), lgwPwr);
    data += F("</select></td></tr>");
    data += F("<tr><td><label>Datenrate (Baud):</label></td><td><select name='lgwDataRate'>");
    String lgwDR = settings->Get("lgwDataRate", "17241");
    data += GetOption("4800",  lgwDR); data += GetOption("9600",  lgwDR); data += GetOption("17241", lgwDR);
    data += GetOption("19200", lgwDR); data += GetOption("38400", lgwDR); data += GetOption("57600", lgwDR);
    data += F("</select></td></tr>");
    data += F("<tr><td><label>RSSI-Filter (dBm):</label></td><td><input name='lgwRssiThreshold' size='7' maxlength='5' value='"); data += settings->Get("lgwRssiThreshold", "-200"); data += F("'></td></tr>");
    data += F("<tr><td><label>Encrypt-Key (16 Byte Hex):</label></td><td><input name='lgwEncryptKey' size='40' maxlength='32' value='"); data += settings->Get("lgwEncryptKey", ""); data += F("'></td></tr>");
    data += F("<tr><td><label>Watchdog-Timeout (s):</label></td><td><input name='lgwWatchdog' size='7' maxlength='5' value='"); data += settings->Get("lgwWatchdog", "0"); data += F("'></td></tr>");
    data += F("</table>");
    data += F("<br><input type='submit' value='&#128190; LGW speichern'>");
    data += F("</div></form>");
    m_webserver.sendContent(data); data = "";

    // -- Sende-Verhalten --
    data += F("<form method='post' action='/save_send' data-tab='radio'>");
    data += F("<div class='card' style='margin-bottom:12px'>");
    data += F("<h2>&#128228; Sende-Verhalten</h2><table>");
    data += F("<tr><td><label>SendMode:</label></td><td><select name='SendMode'>");
    String sendMode = settings->Get("SendMode", "0");
    data += GetOption("0", sendMode); data += GetOption("1", sendMode); data += GetOption("2", sendMode);
    data += F("</select></td></tr>");
    data += F("<tr><td><label>SendRetries:</label></td><td><input name='SendRetries' size='5' maxlength='3' value='"); data += settings->Get("SendRetries", "3"); data += F("'></td></tr>");
    data += F("<tr><td><label>Optionen:</label></td><td>");
    data += F("<input name='SendHumidity' type='checkbox' value='true' "); data += settings->Get("SendHumidity", "true") == "true" ? "checked" : ""; data += F("> Luftfeuchte&nbsp;&nbsp;");
    data += F("<input name='SendBatteryBeep' type='checkbox' value='true' "); data += settings->Get("SendBatteryBeep", "true") == "true" ? "checked" : ""; data += F("> Batterie-Warnung&nbsp;&nbsp;");
    data += F("<input name='AsDataFull' type='checkbox' value='true' "); data += settings->Get("AsDataFull", "false") == "true" ? "checked" : ""; data += F("> Vollst. Daten&nbsp;&nbsp;");
    data += F("<input name='ToggleLed' type='checkbox' value='true' "); data += settings->Get("ToggleLed", "true") == "true" ? "checked" : ""; data += F("> LED blinken</td></tr>");
    data += F("</table>");
    data += F("<br><input type='submit' value='&#128190; Sende-Verhalten speichern'>");
    data += F("</div></form>");
    m_webserver.sendContent(data); data = "";

    // -- Optionen --
    data += F("<form method='post' action='/save_options' data-tab='exp'>");
    data += F("<div class='card' style='margin-bottom:12px'>");
    data += F("<h2>&#9881;&#65039; Optionen</h2><table><tr><td><label>Flags:</label></td><td>");
    data += F("<input name='UseWiFi' type='checkbox' value='true' "); data += settings->Get("UseWiFi", "true") == "true" ? "checked" : ""; data += F("> WiFi&nbsp;");
    data += F("<input name='UseMDNS' type='checkbox' value='true' "); data += settings->Get("UseMDNS", "") == "true" ? "checked" : ""; data += F("> MDNS&nbsp;");
    data += F("<input name='SendAnalog' type='checkbox' value='true' "); data += settings->Get("SendAnalog", "") == "true" ? "checked" : ""; data += F("> Analog&nbsp;");
    data += F("U@1023: <input name='UAnalog1023' maxlength='5' size='7' value='"); data += settings->Get("UAnalog1023", "1000"); data += F("'> mV&nbsp;");
    data += F("<input name='PRD' type='checkbox' value='true' "); data += settings->Get("PRD", "false") == "true" ? "checked" : ""; data += F("> Druck mit Dezimalen");
    data += F("</td></tr></table>");
    data += F("<br><input type='submit' value='&#128190; Optionen speichern'>");
    data += F("</div></form>");
    m_webserver.sendContent(data); data = "";

    // -- Debug --
    data += F("<form method='post' action='/save_options' data-tab='exp'>");
    data += F("<div class='card' style='margin-bottom:12px'>");
    data += F("<h2>&#128029; Debug</h2>");
    data += F("<table>");
    data += F("<tr><td><label>Debug-Ausgaben:</label></td><td>");
    data += F("<label style='display:inline-flex;align-items:center;gap:8px;cursor:pointer'>");
    data += F("<input name='debug' type='checkbox' value='true'");
    data += settings->GetBool("debug") ? F(" checked") : F("");
    data += F(" onchange='this.form.submit()'>");
    data += F("<span>Serielle Debug-Ausgaben aktivieren</span>");
    data += F("</label>");
    data += F("<p class='info' style='margin-top:8px'>&#9888;&#65039; Nur aktivieren zur Fehlersuche.");
    data += F(" Erh&ouml;ht CPU-Last und verlangsamt den Betrieb.</p>");
    data += F("</td></tr>");
    data += F("<tr><td><label>Debug-Status:</label></td><td>");
    data += F("<span style='font-weight:600;color:");
    data += settings->GetBool("debug") ? F("var(--err)'>&#128308; AKTIV") : F("var(--ok)'>&#128994; INAKTIV");
    data += F("</span>");
    data += F("</td></tr>");
    data += F("</table>");
    data += F("<br><input type='submit' value='&#128190; Debug speichern'>");
    data += F("</div></form>");
    m_webserver.sendContent(data); data = "";

    // -- MCP23008 --
    data += F("<form method='post' action='/save_mcp' data-tab='dev'"); data += Hw(HW_MCP); data += F(">");
    data += F("<div class='card' style='margin-bottom:12px'>");
    data += F("<h2>&#128268; MCP23008</h2><table><tr><td><label>IO-Ports:</label></td><td>");
    for (byte nbr = 0; nbr < 8; nbr++) {
      data += F("IO "); data += String(nbr); data += F(": ");
      data += F("<select name='IO"); data += String(nbr); data += F("' style='width:130px'>");
      String value = settings->Get("IO" + String(nbr), "Input");
      data += GetOption("Input", value);        data += GetOption("Output", value);
      data += GetOption("OLED Off", value);     data += GetOption("OLED On", value);
      data += GetOption("OLED mode=s",    value); data += GetOption("OLED mode=t",    value);
      data += GetOption("OLED mode=h",    value); data += GetOption("OLED mode=th",   value);
      data += GetOption("OLED mode=thp",  value); data += GetOption("OLED mode=thps", value);
      data += F("</select>&nbsp;");
      if (nbr == 3) data += F("<br>");
      m_webserver.sendContent(data); data = "";
    }
    data += F("</td></tr></table>");
    data += F("<br><input type='submit' value='&#128190; MCP23008 speichern'>");
    data += F("</div></form>");
    m_webserver.sendContent(data); data = "";

    // -- OLED --
    data += F("<form method='post' action='/save_oled' data-tab='dev'"); data += Hw(HW_OLED); data += F(">");
    data += F("<div class='card' style='margin-bottom:12px'>");
    data += F("<h2>&#128250; OLED-Display</h2><table>");
    data += F("<tr><td><label>OLED Start:</label></td><td>");
    data += F("On/Off: <select name='oledStart' style='width:80px'>");
    String oledStart = settings->Get("oledStart", "on");
    data += F("<option value='on'"); if (oledStart == "on")  data += F(" selected"); data += F(">ON</option>");
    data += F("<option value='off'"); if (oledStart == "off") data += F(" selected"); data += F(">OFF</option>");
    data += F("</select>");
    data += F(" Modus: <input name='oledMode' size='12' maxlength='16' value='"); data += settings->Get("oledMode", ""); data += F("'>&nbsp;");
    data += F("<input name='oled13' type='checkbox' value='true' "); data += settings->Get("oled13", "false") == "true" ? "checked" : ""; data += F("> 1.3\"");
    data += F("</td></tr></table>");
    data += F("<br><input type='submit' value='&#128190; OLED speichern'>");
    data += F("</div></form>");
    m_webserver.sendContent(data); data = "";

    // -- Weitere Einstellungen --
    data += F("<form method='post' action='/save_misc' data-tab='exp'>");
    data += F("<div class='card' style='margin-bottom:12px'>");
    data += F("<h2>&#128196; Weitere Einstellungen</h2><table>");
    data += F("<tr><td><label>KV-Interval:</label></td><td>");
    data += F("<input name='KVInterval' size='10' maxlength='3' value='"); data += settings->Get("KVInterval", "10"); data += F("'>");
    data += F(" <label style='display:inline'>KV-Identity:</label> <input name='KVIdentity' size='24' maxlength='20' value='"); data += settings->Get("KVIdentity", String(ESP.getChipId())); data += F("'></td></tr>");
    data += F("<tr><td><label>OTA-Server:</label></td><td><input name='otaServer' size='50' maxlength='40' value='"); data += settings->Get("otaServer", ""); data += F("'></td></tr>");
    data += F("<tr><td><label>OTA-Port:</label></td><td><input name='otaPort' size='10' maxlength='5' value='"); data += settings->Get("otaPort", ""); data += F("'></td></tr>");
    data += F("<tr><td><label>OTA-URL:</label></td><td><input name='otaURL' size='50' maxlength='80' value='"); data += settings->Get("otaURL", ""); data += F("'></td></tr>");
    data += F("<tr><td><label>PCA301:</label></td><td><input name='PCA301Plugs' size='50' maxlength='160' value='"); data += settings->Get("PCA301Plugs", ""); data += F("'></td></tr>");
    data += F("<tr><td><label>Flags:</label></td><td><input name='Flags' size='50' maxlength='80' value='"); data += settings->Get("Flags", ""); data += F("'></td></tr>");
    data += F("</table>");
    data += F("<br><input type='submit' value='&#128190; Weitere Einstellungen speichern'>");
    data += F("</div></form>");
    m_webserver.sendContent(data); data = "";

    m_webserver.sendContent(FPSTR(SETUP_TABS_JS));
    m_webserver.sendContent(GetBottom());
    m_webserver.sendContent("");
  delete settings;
  });

  m_webserver.on("/getLogData", [this]() {
    if (!IsAuthentified()) return;
    String data = "";
    if (m_logger->IsEnabled()) {
      while (m_logger->Available()) data += m_logger->Pop() + "\n";
    } else {
      data += F("SYS: ***CLEARLOG***\n");
      data += F("DATA:Logger is disabled\n");
      data += F("SYS:Logger is disabled\n");
    }
    m_webserver.send(200, "text/html", data);
  });

  m_webserver.on("/log", [this]() {
    if (IsAuthentified()) {
      String result; result += GetTop("Log"); result += GetNavigation();
      result += FPSTR(on_log); result += GetBottom();
      m_webserver.send(200, "text/html", result);
    }
  });

  m_webserver.on("/login", [this]() {
    String msg;
    if (m_webserver.hasArg("DISCONNECT")) {
      NewSession();                                  // the old cookie is no longer valid
      m_webserver.sendContent(F("HTTP/1.1 301 OK\r\nSet-Cookie: LGWSID=; Path=/; Max-Age=0\r\nLocation: /login\r\nCache-Control: no-cache\r\n\r\n"));
      return;
    }
    if (m_webserver.hasArg("PASSWORD")) {
      if (m_password.length() > 0 && m_webserver.arg("PASSWORD") == m_password) {
        m_webserver.sendContent(String(F("HTTP/1.1 301 OK\r\nSet-Cookie: LGWSID=")) + m_session +
          F("; Path=/; HttpOnly; SameSite=Strict\r\nLocation: /\r\nCache-Control: no-cache\r\n\r\n"));
        return;
      }
      delay(500);                                    // slows down guessing the password
      msg = "Login fehlgeschlagen";
    }
    String content;
    content += F("<!DOCTYPE HTML><html><head><meta charset='utf-8'>");
    content += F("<meta name='viewport' content='width=device-width,initial-scale=1'>");
    content += FPSTR(LGWMQTT_FAVICON);
    content += F("<link rel='stylesheet' href='/lgw.css?v="); content += m_stateManager->GetVersion(); content += F("'></head><body>");
    content += F("<div style='display:flex;justify-content:center;align-items:center;min-height:80vh'>");
    content += F("<div class='card' style='min-width:320px;text-align:center'>");
    content += F("<h2>&#127777; LaCrosseGateway V"); content += m_stateManager->GetVersion(); content += F("</h2>");
    content += F("<form action='/login' method='POST' style='box-shadow:none;padding:0'>");
    content += F("<label>Passwort:</label>");
    content += F("<input type='password' name='PASSWORD' placeholder='Passwort eingeben'>");
    content += F("<input type='submit' value='Anmelden' style='width:100%;margin-top:8px'>");
    content += F("</form>");
    if (msg.length() > 0) { content += F("<p style='color:var(--err);margin-top:12px'>&#10060; "); content += msg; content += F("</p>"); }
    content += F("</div></div></body></html>");
    m_webserver.send(200, "text/html", content);
  });

  m_webserver.on("/update", HTTP_GET, [this]() {
    if (IsAuthentified()) {
      String result; result += GetTop("Firmware"); result += GetNavigation();
      result += F("<p><a href='/ota'>&#8592; Firmware-Info und Releases</a></p>");
      result += F("<div class='card' style='margin-bottom:12px'><h2>&#127381; Firmware-Info</h2><table>");
      result += F("<tr><td>Installierte Version:</td><td><span class='badge ok'>V"); result += m_stateManager->GetVersion(); result += F("</span></td></tr>");
      result += FirmwareInfo::BuildRows();
      result += F("</table></div>");
      result += F("<div class='card'><h2>&#128190; Firmware-Datei hochladen</h2>");
      result += F("<p class='info'>Lade eine <code>.bin</code>-Datei vom Computer hoch.</p>");
      result += F("<form method='POST' action='/update_do' enctype='multipart/form-data' id='upform'>");
      result += F("<label>Firmware-Datei (.bin):</label>");
      result += F("<input type='file' name='firmware' accept='.bin' required id='upfile' style='margin-bottom:12px'>");
      result += F("<br><input type='submit' value='&#128190; Firmware flashen' id='upbtn'></form>");
      result += F("<div id='uprogwrap' class='progress-wrap' style='display:none'>");
      result += F("<div class='progress-bar-bg'><div id='uprog' class='progress-bar' style='width:2%'>0%</div></div>");
      result += F("<p id='uprogstat' class='info'>Uploading...</p></div>");
      result += F("<script>"
        "function upEl(i){return document.getElementById(i);}"
        "function upSet(p,t,err){var b=upEl('uprog');b.style.width=p+'%';b.textContent=p+'%';"
          "b.style.background=err?'var(--err)':'';upEl('uprogstat').textContent=t;}"
        "function upWait(n){fetch('/state',{cache:'no-store'}).then(function(r){if(r.ok)location.href='/';else throw 0;})"
          ".catch(function(){if(n>0)setTimeout(function(){upWait(n-1);},2000);"
          "else upEl('uprogstat').textContent='Gateway antwortet nicht. Bitte Seite neu laden.';});}"
        "upEl('upform').addEventListener('submit',function(e){e.preventDefault();var f=upEl('upfile').files[0];"
          "if(!f){alert('Bitte eine .bin-Datei ausw\\u00e4hlen');return;}"
          "f.slice(0,2).arrayBuffer().then(function(h){var b=new Uint8Array(h);"
            "if(!(b[0]==0xE9||(b[0]==0x1F&&b[1]==0x8B))){alert('Das ist keine ESP8266-Firmware (.bin oder .bin.gz).');return;}"
            "upEl('upbtn').disabled=true;upEl('uprogwrap').style.display='block';upSet(0,'Lade hoch ...');"
            "var fd=new FormData();fd.append('firmware',f);var x=new XMLHttpRequest();"
            "x.upload.onprogress=function(ev){if(!ev.lengthComputable)return;var p=Math.round(ev.loaded*100/ev.total);"
              "upSet(p,p<100?'Lade hoch: '+Math.round(ev.loaded/1024)+' von '+Math.round(ev.total/1024)+' KB':'Firmware wird geschrieben ...');};"
            "x.onload=function(){if(x.status==200){upSet(100,'Update OK, Gateway startet neu ...');setTimeout(function(){upWait(30);},4000);}"
              "else{upSet(100,'Fehler: '+(x.responseText||x.status),true);upEl('upbtn').disabled=false;}};"
            "x.onerror=function(){upSet(0,'Verbindung unterbrochen, Update nicht abgeschlossen.',true);upEl('upbtn').disabled=false;};"
            "x.open('POST','/update_do');x.send(fd);});"
        "});</script></div>");
      result += GetBottom();
      m_webserver.send(200, "text/html", result);
    }
  });

  m_webserver.on("/update_do", HTTP_POST,
    [this]() {
      if (!RequestAllowed()) { m_webserver.send(403, "text/plain", "Nicht angemeldet"); return; }
      if (Update.hasError()) m_webserver.send(500, "text/plain", "Update fehlgeschlagen: " + String(Update.getErrorString()));
      else { FirmwareInfo::RecordFlash(m_uploadFileName); m_webserver.send(200, "text/plain", "OK"); delay(1000); ESP.restart(); }
    },
    [this]() {
      if (!RequestAllowed()) return;                 // without login nothing is written to the flash
      HTTPUpload& upload = m_webserver.upload();
      if (upload.status == UPLOAD_FILE_START) {
        m_logger->println(String(F("Firmware-Update: ")) + upload.filename);
        m_uploadFileName = upload.filename;
        uint32_t maxSketchSpace = (ESP.getFreeSketchSpace() - 0x1000) & 0xFFFFF000;
        if (!Update.begin(maxSketchSpace, U_FLASH))
          m_logger->println(String(F("Update.begin Fehler: ")) + String(Update.getErrorString()));
      } else if (upload.status == UPLOAD_FILE_WRITE) {
        if (Update.write(upload.buf, upload.currentSize) != upload.currentSize)
          m_logger->println(String(F("Update.write Fehler: ")) + String(Update.getErrorString()));
      } else if (upload.status == UPLOAD_FILE_END) {
        if (Update.end(true)) m_logger->println(String(F("Update OK, Groesse: ")) + String(upload.totalSize));
        else m_logger->println(String(F("Update.end Fehler: ")) + String(Update.getErrorString()));
      } else if (upload.status == UPLOAD_FILE_ABORTED) {
        Update.end(false);
        m_logger->println(F("Firmware-Update abgebrochen"));
      }
    }
  );

  m_webserver.onNotFound([this]() { m_webserver.send(404, "text/plain", "Not Found"); });
  m_webserver.begin();
}
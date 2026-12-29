/*
  ============================================================
  CIPHER-32 - Pocket Cyber Console  |  LITE VERSION (single sketch, fits default partition)
  ============================================================
  ESP32 ONLY. No nRF. No wiring. No extra library to install.
  (WiFi and WebServer are built into the ESP32 board package.)

  Everything in ONE code:
    - Dark cinematic UI (hero, cards, red accent)
    - Live status: clients, uptime, memory, chip, CPU, MAC
    - Wi-Fi scanner: SAFE / CAUTION / RISKY + same-name warning
    - Channel congestion chart
    - LED control: ON / OFF / BLINK
    - Live event logs
    - Report download (CSV)

  Defensive tool for your own lab / awareness only.
  It does NOT attack, jam, deauth, or steal passwords.

  How to use:
    1. Upload to ESP32 Dev Module (same COM port as before).
       Default partition scheme is fine for this lite version.
    2. Join Wi-Fi: CIPHER-32   Password: cipher32
    3. Open: http://192.168.4.1
    4. Tap SCAN WI-FI. Wait 5-10 seconds each.
       During a scan the page may pause - that is normal.

  Serial Monitor baud: 115200
  ============================================================
*/

#include <WiFi.h>
#include <WebServer.h>

const char* AP_SSID = "CIPHER-32";
const char* AP_PASSWORD = "cipher32";
const int LED_PIN = 2;

WebServer server(80);

// ---------- LED ----------
int ledMode = 0;  // 0 OFF, 1 ON, 2 BLINK
bool ledState = false;
unsigned long lastBlink = 0;

String ledModeName() {
  if (ledMode == 1) return "ON";
  if (ledMode == 2) return "BLINK";
  return "OFF";
}
void applyLed() {
  if (ledMode == 1) ledState = true;
  if (ledMode == 0) ledState = false;
  digitalWrite(LED_PIN, ledState ? HIGH : LOW);
}

// ---------- Logs (ring buffer in RAM) ----------
const int MAX_LOGS = 40;
String logsArr[MAX_LOGS];
int logCount = 0;

void addLog(const String& msg) {
  String line = "[" + String(millis() / 1000) + "s] " + msg;
  if (logCount < MAX_LOGS) {
    logsArr[logCount++] = line;
  } else {
    for (int i = 1; i < MAX_LOGS; i++) logsArr[i - 1] = logsArr[i];
    logsArr[MAX_LOGS - 1] = line;
  }
  Serial.println(line);
}

// ---------- Stored scan results (for report) ----------
struct WifiNet {
  String ssid; int rssi; int channel; String security; String risk; String mac; int sameName;
};
const int MAX_NETS = 32;
WifiNet wifiNets[MAX_NETS];
int wifiCount = 0;
int lastClients = -1;

// ---------- Helpers ----------
String jsonEscape(String s) {
  s.replace("\\", "\\\\");
  s.replace("\"", "\\\"");
  s.replace("\n", " ");
  s.replace("\r", " ");
  return s;
}
String csvEscape(String s) {
  s.replace("\"", "\"\"");
  return "\"" + s + "\"";
}
String securityName(wifi_auth_mode_t mode) {
  switch (mode) {
    case WIFI_AUTH_OPEN:            return "OPEN";
    case WIFI_AUTH_WEP:             return "WEP";
    case WIFI_AUTH_WPA_PSK:         return "WPA";
    case WIFI_AUTH_WPA2_PSK:        return "WPA2";
    case WIFI_AUTH_WPA_WPA2_PSK:    return "WPA/WPA2";
    case WIFI_AUTH_WPA2_ENTERPRISE: return "WPA2-ENT";
    case WIFI_AUTH_WPA3_PSK:        return "WPA3";
    case WIFI_AUTH_WPA2_WPA3_PSK:   return "WPA2/WPA3";
    default:                        return "OTHER";
  }
}
String riskName(wifi_auth_mode_t mode) {
  if (mode == WIFI_AUTH_OPEN || mode == WIFI_AUTH_WEP) return "RISKY";
  if (mode == WIFI_AUTH_WPA_PSK) return "CAUTION";
  return "SAFE";
}

// ---------- API handlers ----------
void handleStatus() {
  String j = "{";
  j += "\"led\":\"" + ledModeName() + "\",";
  j += "\"clients\":" + String(WiFi.softAPgetStationNum()) + ",";
  j += "\"uptime\":" + String(millis() / 1000) + ",";
  j += "\"heap\":" + String(ESP.getFreeHeap()) + ",";
  j += "\"chip\":\"" + jsonEscape(String(ESP.getChipModel())) + "\",";
  j += "\"cpu\":" + String(ESP.getCpuFreqMHz()) + ",";
  j += "\"mac\":\"" + WiFi.softAPmacAddress() + "\",";
  j += "\"wifiCount\":" + String(wifiCount);
  j += "}";
  server.send(200, "application/json", j);
}

void handleWifiScan() {
  addLog("Wi-Fi scan started");
  int n = WiFi.scanNetworks(false, true);
  wifiCount = 0;
  if (n > 0) {
    int idx[64];
    int count = n > 64 ? 64 : n;
    for (int i = 0; i < count; i++) idx[i] = i;
    for (int i = 0; i < count - 1; i++)
      for (int k = i + 1; k < count; k++)
        if (WiFi.RSSI(idx[k]) > WiFi.RSSI(idx[i])) { int t = idx[i]; idx[i] = idx[k]; idx[k] = t; }

    for (int k = 0; k < count && wifiCount < MAX_NETS; k++) {
      int i = idx[k];
      String ssid = WiFi.SSID(i);
      int same = 0;
      if (ssid.length())
        for (int m = 0; m < n; m++) if (WiFi.SSID(m) == ssid) same++;
      wifiNets[wifiCount].ssid = ssid.length() ? ssid : "(hidden network)";
      wifiNets[wifiCount].rssi = WiFi.RSSI(i);
      wifiNets[wifiCount].channel = WiFi.channel(i);
      wifiNets[wifiCount].security = securityName(WiFi.encryptionType(i));
      wifiNets[wifiCount].risk = riskName(WiFi.encryptionType(i));
      wifiNets[wifiCount].mac = WiFi.BSSIDstr(i);
      wifiNets[wifiCount].sameName = same;
      wifiCount++;
    }
  }
  WiFi.scanDelete();
  addLog("Wi-Fi scan done: " + String(wifiCount) + " networks");

  String j = "{\"count\":" + String(wifiCount) + ",\"networks\":[";
  for (int i = 0; i < wifiCount; i++) {
    if (i) j += ",";
    j += "{\"ssid\":\"" + jsonEscape(wifiNets[i].ssid) + "\",";
    j += "\"rssi\":" + String(wifiNets[i].rssi) + ",";
    j += "\"channel\":" + String(wifiNets[i].channel) + ",";
    j += "\"security\":\"" + wifiNets[i].security + "\",";
    j += "\"risk\":\"" + wifiNets[i].risk + "\",";
    j += "\"mac\":\"" + wifiNets[i].mac + "\",";
    j += "\"sameName\":" + String(wifiNets[i].sameName) + "}";
  }
  j += "]}";
  server.send(200, "application/json", j);
}

void handleLogs() {
  String j = "{\"logs\":[";
  for (int i = 0; i < logCount; i++) {
    if (i) j += ",";
    j += "\"" + jsonEscape(logsArr[i]) + "\"";
  }
  j += "]}";
  server.send(200, "application/json", j);
}

void handleReport() {
  String csv = "CIPHER-32 Report\r\n";
  csv += "Uptime seconds," + String(millis() / 1000) + "\r\n\r\n";
  csv += "WI-FI NETWORKS\r\nSSID,Signal dBm,Channel,Security,Risk,MAC,SameNameCount\r\n";
  if (wifiCount == 0) csv += "No Wi-Fi scan yet - run SCAN WI-FI first\r\n";
  for (int i = 0; i < wifiCount; i++) {
    csv += csvEscape(wifiNets[i].ssid) + "," + String(wifiNets[i].rssi) + "," +
           String(wifiNets[i].channel) + "," + wifiNets[i].security + "," +
           wifiNets[i].risk + "," + wifiNets[i].mac + "," +
           String(wifiNets[i].sameName) + "\r\n";
  }
  csv += "\r\nLOGS\r\n";
  for (int i = 0; i < logCount; i++) csv += csvEscape(logsArr[i]) + "\r\n";

  server.sendHeader("Content-Disposition", "attachment; filename=cipher32-report.csv");
  server.send(200, "text/csv", csv);
  addLog("Report downloaded");
}

void handleLed(const String& mode) {
  if (mode == "on") ledMode = 1;
  else if (mode == "blink") ledMode = 2;
  else ledMode = 0;
  applyLed();
  addLog("LED " + ledModeName());
  handleStatus();
}

// ---------- Dark cinematic UI ----------
void handleRoot() {
  String html = R"HTML(
<!DOCTYPE html>
<html lang="en">
<head>
<meta charset="UTF-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>CIPHER-32</title>
<style>
  *{box-sizing:border-box;margin:0;padding:0}
  body{background:#141414;color:#fff;font-family:Arial,Helvetica,sans-serif;overflow-x:hidden}
  .nav{position:fixed;top:0;left:0;right:0;z-index:10;display:flex;align-items:center;gap:26px;
    padding:16px 4%;background:linear-gradient(180deg,rgba(0,0,0,.85),transparent)}
  .logo{color:#e50914;font-size:30px;font-weight:900;letter-spacing:1px}
  .nav a{color:#e5e5e5;text-decoration:none;font-size:14px}
  .nav a:hover{color:#b3b3b3}
  .hero{min-height:62vh;display:flex;flex-direction:column;justify-content:flex-end;
    padding:110px 4% 42px;background:
    radial-gradient(900px 420px at 85% 10%,rgba(229,9,20,.38),transparent 60%),
    radial-gradient(700px 380px at 10% 90%,rgba(229,9,20,.18),transparent 60%),
    linear-gradient(180deg,#1f1f1f,#141414)}
  .hero h1{font-size:clamp(44px,9vw,92px);font-weight:900;line-height:.95;letter-spacing:1px}
  .hero h1 span{color:#e50914}
  .hero p{max-width:640px;margin:18px 0 8px;color:#e5e5e5;font-size:17px;line-height:1.55}
  .badges{display:flex;gap:10px;flex-wrap:wrap;margin:14px 0 24px}
  .badge{border:1px solid #808080;color:#e5e5e5;padding:4px 10px;font-size:13px;border-radius:3px}
  .badge.red{border-color:#e50914;color:#fff;background:rgba(229,9,20,.18)}
  .actions{display:flex;gap:12px;flex-wrap:wrap}
  .btn{border:0;border-radius:5px;padding:13px 28px;font-size:17px;font-weight:700;cursor:pointer}
  .btn.play{background:#fff;color:#000}.btn.play:hover{background:rgba(255,255,255,.75)}
  .btn.more{background:rgba(109,109,110,.7);color:#fff}.btn.more:hover{background:rgba(109,109,110,.45)}
  .btn:disabled{opacity:.55;cursor:wait}
  section{padding:8px 4% 10px}
  section h2{font-size:21px;margin:22px 0 12px}
  .row{display:flex;gap:10px;overflow-x:auto;padding:6px 2px 16px;scrollbar-width:none}
  .row::-webkit-scrollbar{display:none}
  .card{flex:0 0 240px;background:#222;border-radius:7px;padding:18px;min-height:138px;
    transition:transform .25s ease,background .25s ease;cursor:default}
  .card:hover{transform:scale(1.05);background:#2b2b2b}
  .card .big{font-size:30px;font-weight:900;margin:8px 0 4px;word-break:break-word}
  .card .small{color:#b3b3b3;font-size:13px;line-height:1.6;word-break:break-word}
  .card .title{font-size:18px;font-weight:800;word-break:break-word}
  .tag{display:inline-block;padding:3px 9px;border-radius:3px;font-size:12px;font-weight:800;letter-spacing:.5px}
  .safe{background:#1db954;color:#000}.caution{background:#f5c518;color:#000}.risky{background:#e50914;color:#fff}
  .warn{color:#f5c518;font-weight:700}
  .empty{color:#808080;padding:10px 2px 18px}
  .bars{display:flex;align-items:flex-end;gap:8px;height:130px;padding:10px 2px 4px}
  .barwrap{flex:1;text-align:center;color:#b3b3b3;font-size:12px}
  .bar{background:linear-gradient(180deg,#e50914,#7a050c);border-radius:4px 4px 0 0;margin:0 auto 6px;width:70%}
  .ledrow{display:flex;gap:12px;flex-wrap:wrap;padding-bottom:16px}
  .logs{background:#000;border-radius:7px;padding:16px;font-family:monospace;font-size:13px;
    line-height:1.8;color:#d6d6d6;max-height:260px;overflow:auto;white-space:pre-wrap}
  footer{padding:34px 4% 46px;color:#808080;font-size:13px;line-height:1.8}
  .spin{display:inline-block;width:16px;height:16px;border:3px solid rgba(255,255,255,.35);
    border-top-color:#fff;border-radius:50%;animation:sp .7s linear infinite;vertical-align:-3px;margin-right:8px}
  @keyframes sp{to{transform:rotate(360deg)}}
</style>
</head>
<body>
  <div class="nav">
    <div class="logo">CIPHER-32</div>
    <a href="#wifi">Wi-Fi</a><a href="#channels">Channels</a><a href="#logs">Logs</a>
  </div>

  <div class="hero">
    <h1>Your pocket<br><span>security console.</span></h1>
    <p>Scan the air around you. See weak Wi-Fi, fake-name warnings,
       crowded channels — live, from one tiny chip.</p>
    <div class="badges">
      <span class="badge red">● LIVE</span><span class="badge" id="bClients">Devices: ...</span>
      <span class="badge" id="bUptime">Uptime: ...</span><span class="badge" id="bLed">LED: ...</span>
    </div>
    <div class="actions">
      <button class="btn play" id="wifiBtn" onclick="scanWifi()">▶ &nbsp;Scan Wi-Fi</button>
      <button class="btn more" onclick="location.href='/api/report.csv'">Download Report</button>
    </div>
  </div>

  <section>
    <h2>Console status</h2>
    <div class="row" id="statusRow"></div>
  </section>

  <section id="wifi">
    <h2>Wi-Fi networks near you</h2>
    <div class="row" id="wifiRow"><div class="empty">Press Scan Wi-Fi to begin.</div></div>
  </section>

  <section id="channels">
    <h2>Channel congestion</h2>
    <div id="channelBox"><div class="empty">Channel chart appears after a Wi-Fi scan.</div></div>
  </section>


  <section>
    <h2>LED control</h2>
    <div class="ledrow">
      <button class="btn play" onclick="setLed('on')">LED ON</button>
      <button class="btn more" onclick="setLed('off')">LED OFF</button>
      <button class="btn more" onclick="setLed('blink')">BLINK</button>
    </div>
  </section>

  <section id="logs">
    <h2>Live logs</h2>
    <div class="logs" id="logBox">Loading...</div>
  </section>

  <footer>
    CIPHER-32 Pocket Cyber Console — defensive awareness tool for your own lab.<br>
    It does not attack, jam, or steal passwords. Stay legal, stay curious.
  </footer>

<script>
const $ = id => document.getElementById(id);
function esc(s){return String(s).replace(/[&<>"']/g,c=>({'&':'&amp;','<':'&lt;','>':'&gt;','"':'&quot;',"'":'&#39;'}[c]))}
function signalBars(rssi){
  if(rssi>=-55)return '▂▄▆█ Excellent';
  if(rssi>=-65)return '▂▄▆_ Good';
  if(rssi>=-75)return '▂▄__ Fair';
  return '▂___ Weak';
}
async function refreshStatus(){
  try{
    const d=await (await fetch('/api/status')).json();
    $('bClients').textContent='Devices: '+d.clients;
    $('bUptime').textContent='Uptime: '+d.uptime+' sec';
    $('bLed').textContent='LED: '+d.led;
    const cards=[
      ['Connected devices',d.clients,'on CIPHER-32 hotspot'],
      ['Uptime',d.uptime+' sec','since last restart'],
      ['Free memory',Math.round(d.heap/1024)+' KB','RAM available'],
      ['Chip',d.chip,d.cpu+' MHz'],
      ['MAC address',d.mac,'hotspot identity'],
      ['Last scan',d.wifiCount+' Wi-Fi networks','in this session']
    ];
    $('statusRow').innerHTML=cards.map(c=>
      `<div class="card"><div class="small">${esc(c[0])}</div>
       <div class="big">${esc(c[1])}</div><div class="small">${esc(c[2])}</div></div>`).join('');
  }catch(e){}
}
async function refreshLogs(){
  try{
    const d=await (await fetch('/api/logs')).json();
    $('logBox').textContent=d.logs.join('\n')||'No logs yet.';
    $('logBox').scrollTop=$('logBox').scrollHeight;
  }catch(e){}
}
async function scanWifi(){
  const b=$('wifiBtn'); b.disabled=true; b.innerHTML='<span class="spin"></span>Scanning...';
  $('wifiRow').innerHTML='<div class="empty">Scanning the air... wait 5-10 seconds.</div>';
  try{
    const d=await (await fetch('/api/wifi')).json();
    if(!d.networks.length){$('wifiRow').innerHTML='<div class="empty">No network found. Move closer and scan again.</div>';}
    else{
      $('wifiRow').innerHTML=d.networks.map(n=>`
        <div class="card">
          <span class="tag ${n.risk.toLowerCase()}">${esc(n.risk)}</span>
          <div class="title" style="margin-top:10px">${esc(n.ssid)}</div>
          <div class="small">${signalBars(n.rssi)} · ${n.rssi} dBm<br>
          Channel ${n.channel} · ${esc(n.security)}<br>${esc(n.mac)}
          ${n.sameName>1?`<br><span class="warn">⚠ Same name x${n.sameName} — verify, possible fake Wi-Fi</span>`:''}
          </div>
        </div>`).join('');
      drawChannels(d.networks);
    }
  }catch(e){$('wifiRow').innerHTML='<div class="empty">Scan interrupted. Reconnect to CIPHER-32 and try again.</div>';}
  b.disabled=false; b.innerHTML='▶ &nbsp;Scan Wi-Fi';
  refreshStatus(); refreshLogs();
}
function drawChannels(nets){
  const counts={};
  nets.forEach(n=>counts[n.channel]=(counts[n.channel]||0)+1);
  const chans=Object.keys(counts).map(Number).sort((a,b)=>a-b);
  const max=Math.max(...chans.map(c=>counts[c]));
  $('channelBox').innerHTML='<div class="bars">'+chans.map(c=>
    `<div class="barwrap"><div>${counts[c]}</div>
     <div class="bar" style="height:${20+80*counts[c]/max}px"></div>CH ${c}</div>`).join('')+'</div>';
}
async function setLed(mode){await fetch('/api/led/'+mode);refreshStatus();refreshLogs();}
refreshStatus();refreshLogs();
setInterval(refreshStatus,3000);
setInterval(refreshLogs,5000);
</script>
</body>
</html>
)HTML";
  server.send(200, "text/html", html);
}

// ---------- Setup / Loop ----------
void setup() {
  Serial.begin(115200);
  delay(800);
  pinMode(LED_PIN, OUTPUT);
  applyLed();

  WiFi.mode(WIFI_AP_STA);
  bool ok = WiFi.softAP(AP_SSID, AP_PASSWORD);

  Serial.println();
  Serial.println("================================");
  Serial.println(" CIPHER-32 Pocket Cyber Console");
  Serial.println(" LITE VERSION");
  Serial.println("================================");
  if (!ok) {
    Serial.println("ERROR: Hotspot start failed. Press EN/RST and try again.");
    return;
  }


  server.on("/", handleRoot);
  server.on("/api/status", handleStatus);
  server.on("/api/wifi", handleWifiScan);
  server.on("/api/logs", handleLogs);
  server.on("/api/report.csv", handleReport);
  server.on("/api/led/on", []() { handleLed("on"); });
  server.on("/api/led/off", []() { handleLed("off"); });
  server.on("/api/led/blink", []() { handleLed("blink"); });
  server.onNotFound([]() {
    server.sendHeader("Location", "/");
    server.send(302, "text/plain", "Go to /");
  });
  server.begin();

  addLog("CIPHER-32 LITE ready");
  Serial.print("Hotspot : "); Serial.println(AP_SSID);
  Serial.print("Password: "); Serial.println(AP_PASSWORD);
  Serial.print("Open    : http://"); Serial.println(WiFi.softAPIP());
}

void loop() {
  server.handleClient();

  int clients = WiFi.softAPgetStationNum();
  if (clients != lastClients) {
    if (lastClients >= 0) addLog("Connected devices: " + String(clients));
    lastClients = clients;
  }

  if (ledMode == 2 && millis() - lastBlink >= 400) {
    lastBlink = millis();
    ledState = !ledState;
    digitalWrite(LED_PIN, ledState ? HIGH : LOW);
  }
}

#include <WiFi.h>
#include <WebServer.h>

// ================== WiFi CONFIG ==================
const char* ssid     = "";      // <-- change
const char* password = "";  // <-- change

// ================== UART PINS ====================
#define RX1_PIN 2   // D2 on your ESP32-S (from STM32 TX)
#define TX1_PIN 4   // D4 on your ESP32-S (to STM32 RX, optional)

// ================== GLOBAL SENSOR VALUES =========
int   T  = 0;   // temperature
int   H  = 0;   // humidity
float SO = 0;   // soil
float LI = 0;   // light
float NO = 0;   // noise
int   P  = 0;   // presence (0/1)

bool  hasData = false;  // becomes true after first valid frame

// ================== WEB SERVER ===================
WebServer server(80);

// Simple HTML dashboard with auto-refresh via JS
const char INDEX_HTML[] PROGMEM = R"HTML(
<!DOCTYPE html>
<html>
<head>
  <meta charset="UTF-8">
  <title>STM32 + ESP32 Environment Dashboard</title>
  <style>
    body {
      font-family: Arial, sans-serif;
      background: #111827;
      color: #e5e7eb;
      margin: 0;
      padding: 0;
    }
    .container {
      max-width: 900px;
      margin: 2rem auto;
      padding: 1.5rem;
      background: #020617;
      border-radius: 16px;
      box-shadow: 0 15px 40px rgba(0,0,0,0.5);
    }
    h1 {
      text-align: center;
      margin-bottom: 0.5rem;
    }
    .subtitle {
      text-align: center;
      color: #9ca3af;
      margin-bottom: 1.5rem;
      font-size: 0.9rem;
    }
    .grid {
      display: grid;
      grid-template-columns: repeat(auto-fit, minmax(150px, 1fr));
      gap: 1rem;
    }
    .card {
      background: #020617;
      border-radius: 12px;
      padding: 1rem;
      border: 1px solid #1f2937;
    }
    .label {
      font-size: 0.8rem;
      color: #9ca3af;
      text-transform: uppercase;
      letter-spacing: 0.08em;
      margin-bottom: 0.2rem;
    }
    .value {
      font-size: 1.6rem;
      font-weight: bold;
    }
    .unit {
      font-size: 0.9rem;
      color: #9ca3af;
      margin-left: 0.2rem;
    }
    .presence-on {
      color: #22c55e;
    }
    .presence-off {
      color: #ef4444;
    }
    .footer {
      text-align: center;
      margin-top: 1.5rem;
      font-size: 0.8rem;
      color: #6b7280;
    }
  </style>
</head>
<body>
  <div class="container">
    <h1>Environment Dashboard</h1>
    <div class="subtitle">
      Data from STM32 → ESP32 (UART) – auto refresh every 1s
    </div>

    <div id="status" class="subtitle" style="margin-top:-0.5rem;"></div>

    <div class="grid">
      <div class="card">
        <div class="label">Temperature</div>
        <div class="value"><span id="T">--</span><span class="unit">°C</span></div>
      </div>
      <div class="card">
        <div class="label">Humidity</div>
        <div class="value"><span id="H">--</span><span class="unit">%</span></div>
      </div>
      <div class="card">
        <div class="label">Soil Moisture</div>
        <div class="value"><span id="SO">--</span><span class="unit">%</span></div>
      </div>
      <div class="card">
        <div class="label">Light Level</div>
        <div class="value"><span id="LI">--</span><span class="unit">%</span></div>
      </div>
      <div class="card">
        <div class="label">Noise Level</div>
        <div class="value"><span id="NO">--</span><span class="unit">%</span></div>
      </div>
      <div class="card">
        <div class="label">Presence</div>
        <div class="value">
          <span id="P" class="presence-off">No</span>
        </div>
      </div>
    </div>

    <div class="footer">
      ESP32 Web Dashboard – refreshes via <code>/data</code> JSON
    </div>
  </div>

  <script>
    async function updateData() {
      try {
        const res = await fetch('/data');
        const data = await res.json();

        document.getElementById('T').textContent  = data.T.toFixed(0);
        document.getElementById('H').textContent  = data.H.toFixed(0);
        document.getElementById('SO').textContent = data.SO.toFixed(0);
        document.getElementById('LI').textContent = data.LI.toFixed(0);
        document.getElementById('NO').textContent = data.NO.toFixed(0);

        const pElem = document.getElementById('P');
        if (data.P === 1) {
          pElem.textContent = 'Yes';
          pElem.classList.add('presence-on');
          pElem.classList.remove('presence-off');
        } else {
          pElem.textContent = 'No';
          pElem.classList.add('presence-off');
          pElem.classList.remove('presence-on');
        }

        document.getElementById('status').textContent =
          'Last update: ' + new Date().toLocaleTimeString();
      } catch (e) {
        document.getElementById('status').textContent =
          'Error fetching data – check ESP32/STM32 connection.';
      }
    }

    // Initial load + periodic refresh
    updateData();
    setInterval(updateData, 1000);
  </script>
</body>
</html>
)HTML";

// ================== UART PARSING =================

// Read one line ending with '\n' from Serial1 (non-blocking)
bool readLineFromSTM32(String &line) {
  while (Serial1.available() > 0) {
    char c = Serial1.read();
    if (c == '\n') {
      return true;          // line complete
    } else if (c != '\r') { // ignore CR
      line += c;
    }
  }
  return false;
}

bool parseSensorLine(const String &line) {
  // Example line: T=27,H=65,SO=99,LI=16,NO=2,P=0
  int t, h, p;
  float so, li, no;

  int n = sscanf(line.c_str(),
                 "T=%d,H=%d,SO=%f,LI=%f,NO=%f,P=%d",
                 &t, &h, &so, &li, &no, &p);

  if (n == 6) {
    T  = t;
    H  = h;
    SO = so;
    LI = li;
    NO = no;
    P  = p;
    hasData = true;
    return true;
  }
  return false;
}

// ================== HTTP HANDLERS ================

void handleRoot() {
  server.send_P(200, "text/html", INDEX_HTML);
}

void handleData() {
  // Simple JSON response with latest values
  String json = "{";
  json += "\"T\":"  + String(T)  + ",";
  json += "\"H\":"  + String(H)  + ",";
  json += "\"SO\":" + String(SO, 2) + ",";
  json += "\"LI\":" + String(LI, 2) + ",";
  json += "\"NO\":" + String(NO, 2) + ",";
  json += "\"P\":"  + String(P);
  json += "}";

  server.send(200, "application/json", json);
}

// ================== SETUP & LOOP =================

void setup() {
  Serial.begin(115200);
  Serial1.begin(115200, SERIAL_8N1, RX1_PIN, TX1_PIN);

  delay(500);
  Serial.println();
  Serial.println("ESP32: starting WiFi...");

  WiFi.mode(WIFI_STA);
  WiFi.begin(ssid, password);

  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println();
  Serial.print("WiFi connected. IP address: ");
  Serial.println(WiFi.localIP());

  server.on("/", handleRoot);
  server.on("/data", handleData);
  server.begin();
  Serial.println("HTTP server started");
}

void loop() {
  // Handle web requests
  server.handleClient();

  // Read from STM32 and update globals
  static String line;
  if (readLineFromSTM32(line)) {
    Serial.print("RAW: ");
    Serial.println(line);

    if (parseSensorLine(line)) {
      Serial.print("Parsed -> ");
      Serial.print("T=");  Serial.print(T);
      Serial.print(" H="); Serial.print(H);
      Serial.print(" SO=");Serial.print(SO);
      Serial.print(" LI=");Serial.print(LI);
      Serial.print(" NO=");Serial.print(NO);
      Serial.print(" P="); Serial.println(P);
    } else {
      Serial.println("Parse FAILED");
    }

    line = "";
  }
}

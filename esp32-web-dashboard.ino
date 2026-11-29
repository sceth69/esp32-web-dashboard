/**
 * ESP32 Wi-Fi Web Dashboard & REST API
 *
 * Features:
 *  - Dark-mode responsive web UI served from PROGMEM
 *  - JSON REST API (/api/status, /api/gpio, /api/all)
 *  - Persistent GPIO states stored in NVS (Preferences)
 *  - Wi-Fi Station mode with automatic Access Point fallback
 *  - mDNS support (http://esp32-dashboard.local)
 *  - Live system telemetry & ADC1 sensor reading
 */

#include <Arduino.h>
#include <ESPmDNS.h>
#include <Preferences.h>
#include <WebServer.h>
#include <WiFi.h>

#include "config.h"

struct GpioChannel {
  uint8_t pin;
  const char* name;
  bool state;
};

// Table-driven GPIO outputs; add or remove channels here.
GpioChannel channels[] = {
    {2, "Built-in LED", false},
    {4, "Relay / Output 1", false},
    {5, "Relay / Output 2", false},
    {18, "Output 3", false},
    {19, "Output 4", false},
};
constexpr size_t CHANNEL_COUNT = sizeof(channels) / sizeof(channels[0]);

WebServer server(80);
Preferences prefs;
bool isApMode = false;

// ---------------------------------------------------------------------------
// Embedded Web Dashboard (HTML + CSS + JS)
// ---------------------------------------------------------------------------
const char INDEX_HTML[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html lang="en">
<head>
  <meta charset="UTF-8">
  <meta name="viewport" content="width=device-width, initial-scale=1.0">
  <title>ESP32 Dashboard</title>
  <style>
    :root {
      --bg: #0f172a;
      --card: #1e293b;
      --border: #334155;
      --text: #f1f5f9;
      --muted: #94a3b8;
      --accent: #38bdf8;
      --on: #22c55e;
      --off: #475569;
    }
    * { box-sizing: border-box; margin: 0; padding: 0; }
    body {
      font-family: system-ui, -apple-system, sans-serif;
      background: var(--bg);
      color: var(--text);
      padding: 1.5rem;
      max-width: 900px;
      margin: 0 auto;
    }
    header {
      display: flex;
      justify-content: space-between;
      align-items: center;
      margin-bottom: 1.5rem;
      flex-wrap: wrap;
      gap: 0.75rem;
    }
    h1 { font-size: 1.5rem; font-weight: 700; }
    .badge {
      font-size: 0.8rem;
      padding: 0.3rem 0.7rem;
      border-radius: 999px;
      background: var(--card);
      border: 1px solid var(--border);
      color: var(--accent);
    }
    .grid {
      display: grid;
      grid-template-columns: repeat(auto-fit, minmax(220px, 1fr));
      gap: 1rem;
      margin-bottom: 1.5rem;
    }
    .card {
      background: var(--card);
      border: 1px solid var(--border);
      border-radius: 12px;
      padding: 1rem 1.25rem;
    }
    .label { font-size: 0.8rem; color: var(--muted); margin-bottom: 0.35rem; }
    .value { font-size: 1.25rem; font-weight: 600; }
    .section-header {
      display: flex;
      justify-content: space-between;
      align-items: center;
      margin-bottom: 0.75rem;
    }
    .bulk-actions { display: flex; gap: 0.5rem; }
    button {
      cursor: pointer;
      border: none;
      border-radius: 8px;
      padding: 0.5rem 0.9rem;
      font-weight: 600;
      font-size: 0.85rem;
      color: #fff;
      background: var(--off);
      transition: opacity 0.15s, background 0.15s;
    }
    button:hover { opacity: 0.9; }
    button.on { background: var(--on); }
    button.accent { background: var(--accent); color: #0f172a; }
    .gpio-card {
      display: flex;
      justify-content: space-between;
      align-items: center;
    }
    .gpio-meta { font-size: 0.78rem; color: var(--muted); }
  </style>
</head>
<body>
  <header>
    <h1>ESP32 Control Dashboard</h1>
    <span class="badge" id="net-badge">Connecting...</span>
  </header>

  <div class="grid">
    <div class="card">
      <div class="label">Uptime</div>
      <div class="value" id="uptime">--</div>
    </div>
    <div class="card">
      <div class="label">Free Heap</div>
      <div class="value" id="heap">--</div>
    </div>
    <div class="card">
      <div class="label">Wi-Fi Signal</div>
      <div class="value" id="rssi">--</div>
    </div>
    <div class="card">
      <div class="label">ADC (GPIO 34)</div>
      <div class="value" id="adc">--</div>
    </div>
  </div>

  <div class="section-header">
    <h2>GPIO Outputs</h2>
    <div class="bulk-actions">
      <button class="accent" onclick="setAll(1)">All ON</button>
      <button onclick="setAll(0)">All OFF</button>
    </div>
  </div>

  <div class="grid" id="gpio-grid"></div>

  <script>
    function formatUptime(sec) {
      const h = Math.floor(sec / 3600);
      const m = Math.floor((sec % 3600) / 60);
      const s = sec % 60;
      return `${h}h ${m}m ${s}s`;
    }

    async function fetchStatus() {
      try {
        const res = await fetch('/api/status');
        const data = await res.json();

        document.getElementById('net-badge').textContent = `${data.mode} • ${data.ip}`;
        document.getElementById('uptime').textContent = formatUptime(data.uptime_s);
        document.getElementById('heap').textContent = `${(data.free_heap / 1024).toFixed(1)} KB`;
        document.getElementById('rssi').textContent = data.mode === 'STA' ? `${data.rssi} dBm` : 'AP Mode';
        document.getElementById('adc').textContent = `${data.adc_raw} (${data.adc_volts.toFixed(2)} V)`;

        const grid = document.getElementById('gpio-grid');
        grid.innerHTML = '';
        data.gpios.forEach(g => {
          const card = document.createElement('div');
          card.className = 'card gpio-card';
          card.innerHTML = `
            <div>
              <div class="value">${g.name}</div>
              <div class="gpio-meta">GPIO ${g.pin}</div>
            </div>
            <button class="${g.state ? 'on' : ''}" onclick="togglePin(${g.pin})">
              ${g.state ? 'ON' : 'OFF'}
            </button>
          `;
          grid.appendChild(card);
        });
      } catch (err) {
        document.getElementById('net-badge').textContent = 'Offline';
      }
    }

    async function togglePin(pin) {
      await fetch(`/api/gpio?pin=${pin}&state=toggle`, { method: 'POST' });
      fetchStatus();
    }

    async function setAll(state) {
      await fetch(`/api/all?state=${state}`, { method: 'POST' });
      fetchStatus();
    }

    fetchStatus();
    setInterval(fetchStatus, 2000);
  </script>
</body>
</html>
)rawliteral";

// ---------------------------------------------------------------------------
// Helpers
// ---------------------------------------------------------------------------

/** Applies a pin state to hardware and persists it to NVS. */
void applyChannelState(GpioChannel& ch, bool newState) {
  ch.state = newState;
  digitalWrite(ch.pin, ch.state ? HIGH : LOW);

  char key[12];
  snprintf(key, sizeof(key), "gpio_%u", ch.pin);
  prefs.putBool(key, ch.state);
}

/** Finds a configured GPIO channel by pin number, or returns nullptr. */
GpioChannel* findChannel(int pin) {
  for (size_t i = 0; i < CHANNEL_COUNT; i++) {
    if (channels[i].pin == pin) {
      return &channels[i];
    }
  }
  return nullptr;
}

/** Builds the JSON payload for /api/status. */
String buildStatusJson() {
  int adcRaw = analogRead(ADC_PIN);
  float adcVolts = (adcRaw / 4095.0f) * 3.3f;

  String json = "{";
  json += "\"chip\":\"" + String(ESP.getChipModel()) + "\",";
  json += "\"mode\":\"" + String(isApMode ? "AP" : "STA") + "\",";
  json += "\"ip\":\"" + (isApMode ? WiFi.softAPIP().toString() : WiFi.localIP().toString()) + "\",";
  json += "\"rssi\":" + String(isApMode ? 0 : WiFi.RSSI()) + ",";
  json += "\"uptime_s\":" + String(millis() / 1000) + ",";
  json += "\"free_heap\":" + String(ESP.getFreeHeap()) + ",";
  json += "\"adc_raw\":" + String(adcRaw) + ",";
  json += "\"adc_volts\":" + String(adcVolts, 3) + ",";
  json += "\"gpios\":[";

  for (size_t i = 0; i < CHANNEL_COUNT; i++) {
    if (i > 0) json += ",";
    json += "{\"pin\":" + String(channels[i].pin);
    json += ",\"name\":\"" + String(channels[i].name) + "\"";
    json += ",\"state\":" + String(channels[i].state ? "true" : "false") + "}";
  }

  json += "]}";
  return json;
}

// ---------------------------------------------------------------------------
// HTTP Route Handlers
// ---------------------------------------------------------------------------

void handleRoot() {
  server.send_P(200, "text/html", INDEX_HTML);
}

void handleStatus() {
  server.send(200, "application/json", buildStatusJson());
}

void handleGpio() {
  if (!server.hasArg("pin")) {
    server.send(400, "application/json", "{\"error\":\"Missing 'pin' parameter\"}");
    return;
  }

  int pin = server.arg("pin").toInt();
  GpioChannel* ch = findChannel(pin);
  if (ch == nullptr) {
    server.send(404, "application/json", "{\"error\":\"Pin not configured\"}");
    return;
  }

  bool nextState = !ch->state;  // Default to toggle if 'state' is omitted
  if (server.hasArg("state")) {
    String arg = server.arg("state");
    arg.toLowerCase();
    if (arg == "1" || arg == "true" || arg == "on") {
      nextState = true;
    } else if (arg == "0" || arg == "false" || arg == "off") {
      nextState = false;
    } else if (arg != "toggle") {
      server.send(400, "application/json", "{\"error\":\"Invalid 'state' value\"}");
      return;
    }
  }

  applyChannelState(*ch, nextState);
  server.send(200, "application/json", buildStatusJson());
}

void handleAll() {
  if (!server.hasArg("state")) {
    server.send(400, "application/json", "{\"error\":\"Missing 'state' parameter (0 or 1)\"}");
    return;
  }

  String arg = server.arg("state");
  arg.toLowerCase();
  bool target = (arg == "1" || arg == "true" || arg == "on");

  for (size_t i = 0; i < CHANNEL_COUNT; i++) {
    applyChannelState(channels[i], target);
  }
  server.send(200, "application/json", buildStatusJson());
}

// ---------------------------------------------------------------------------
// Setup & Loop
// ---------------------------------------------------------------------------

void initGpio() {
  prefs.begin("esp32-dash", false);
  for (size_t i = 0; i < CHANNEL_COUNT; i++) {
    pinMode(channels[i].pin, OUTPUT);
    char key[12];
    snprintf(key, sizeof(key), "gpio_%u", channels[i].pin);
    bool saved = prefs.getBool(key, false);
    applyChannelState(channels[i], saved);
  }
}

void initWiFi() {
  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);

  Serial.print("Connecting to Wi-Fi");
  unsigned long start = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - start < WIFI_CONNECT_TIMEOUT_MS) {
    delay(400);
    Serial.print(".");
  }
  Serial.println();

  if (WiFi.status() == WL_CONNECTED) {
    isApMode = false;
    Serial.print("Connected! IP: ");
    Serial.println(WiFi.localIP());
  } else {
    isApMode = true;
    WiFi.mode(WIFI_AP);
    WiFi.softAP(AP_SSID, strlen(AP_PASSWORD) >= 8 ? AP_PASSWORD : nullptr);
    Serial.print("Wi-Fi failed; started AP '");
    Serial.print(AP_SSID);
    Serial.print("' at IP: ");
    Serial.println(WiFi.softAPIP());
  }

  if (MDNS.begin(MDNS_HOST)) {
    Serial.printf("mDNS active: http://%s.local\n", MDNS_HOST);
  }
}

void setup() {
  Serial.begin(115200);
  delay(200);

  initGpio();
  initWiFi();

  server.on("/", HTTP_GET, handleRoot);
  server.on("/api/status", HTTP_GET, handleStatus);
  server.on("/api/gpio", HTTP_POST, handleGpio);
  server.on("/api/all", HTTP_POST, handleAll);
  server.onNotFound([]() {
    server.send(404, "application/json", "{\"error\":\"Not found\"}");
  });

  server.begin();
  Serial.println("HTTP server started.");
}

void loop() {
  server.handleClient();
}

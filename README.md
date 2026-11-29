# ESP32 Wi-Fi Web Dashboard & REST API

A lightweight, zero-dependency ESP32 web server featuring a dark-mode responsive dashboard, JSON REST API, persistent GPIO states (NVS), and automatic Access Point fallback.

## Features

- **Zero external libraries** — uses only built-in ESP32 Arduino core headers (`WiFi`, `WebServer`, `ESPmDNS`, `Preferences`).
- **Modern Web UI** — embedded responsive dashboard with 2-second live updates.
- **Persistent Outputs** — GPIO states are saved in NVS flash (`Preferences`) and restored on reboot.
- **Wi-Fi STA + AP Fallback** — connects to your router, or spins up `ESP32-Dashboard` (`192.168.4.1`) if Wi-Fi is unreachable.
- **mDNS Support** — access the board at `http://esp32-dashboard.local` without hunting for its IP.
- **Live Telemetry** — uptime, free heap, Wi-Fi RSSI, and ADC1 reading (`GPIO 34`).

## Default Pinout

| GPIO | Role | Notes |
| --- | --- | --- |
| `2` | Built-in LED | Digital output |
| `4` | Relay / Output 1 | Digital output |
| `5` | Relay / Output 2 | Digital output |
| `18` | Output 3 | Digital output |
| `19` | Output 4 | Digital output |
| `34` | Analog Sensor (ADC1) | Input-only (0–3.3 V) |

Edit the `channels[]` array in `esp32-web-dashboard.ino` to customize pins or labels.

## Getting Started

1. **Configure Wi-Fi** in `config.h`:
   ```cpp
   constexpr char WIFI_SSID[]     = "YOUR_WIFI_SSID";
   constexpr char WIFI_PASSWORD[] = "YOUR_WIFI_PASSWORD";
   ```

2. **Flash the ESP32** using either tool:
   - **Arduino IDE**: Open `esp32-web-dashboard.ino`, select your **ESP32 Dev Module** board and port, then click **Upload**.
   - **PlatformIO**:
     ```bash
     pio run -t upload
     pio device monitor
     ```

3. **Open the Dashboard**:
   - Visit `http://esp32-dashboard.local` or the IP printed in the Serial Monitor (`115200` baud).
   - If Wi-Fi fails, connect to the **`ESP32-Dashboard`** Wi-Fi network (password: `esp32admin`) and open `http://192.168.4.1`.

## REST API

| Method | Endpoint | Description |
| --- | --- | --- |
| `GET` | `/api/status` | Returns system telemetry and all GPIO states as JSON |
| `POST` | `/api/gpio?pin=2&state=1` | Sets a pin (`1`/`on`, `0`/`off`, or `toggle`) |
| `POST` | `/api/all?state=0` | Sets all configured outputs ON (`1`) or OFF (`0`) |

### `curl` Examples

```bash
# Get status
curl http://esp32-dashboard.local/api/status

# Toggle built-in LED (GPIO 2)
curl -X POST "http://esp32-dashboard.local/api/gpio?pin=2&state=toggle"

# Turn all outputs OFF
curl -X POST "http://esp32-dashboard.local/api/all?state=0"
```

## License

MIT

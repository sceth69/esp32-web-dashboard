#pragma once

// Wi-Fi credentials (Station mode)
// If connection fails, the ESP32 falls back to Access Point mode.
constexpr char WIFI_SSID[]     = "YOUR_WIFI_SSID";
constexpr char WIFI_PASSWORD[] = "YOUR_WIFI_PASSWORD";

// Fallback Access Point credentials
constexpr char AP_SSID[]     = "ESP32-Dashboard";
constexpr char AP_PASSWORD[] = "esp32admin";  // Min 8 chars, or "" for open AP

// mDNS hostname -> http://esp32-dashboard.local
constexpr char MDNS_HOST[] = "esp32-dashboard";

// Wi-Fi connection timeout before falling back to AP mode (ms)
constexpr unsigned long WIFI_CONNECT_TIMEOUT_MS = 12000;

// Analog input pin (ADC1 only when Wi-Fi is active; GPIO 34 is input-only)
constexpr int ADC_PIN = 34;

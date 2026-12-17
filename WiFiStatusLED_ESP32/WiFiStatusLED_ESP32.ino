/*
 * Projekt:   WLAN-Status-LED fuer ESP32 DevKit V1 (30-Pin, USB-C)
 * Funktion:  Fragt WLAN-SSID und Passwort ueber den Seriellen Monitor (115200 Baud)
 *            ab (nur im RAM, keine Speicherung im Flash), verbindet sich mit einem
 *            2,4-GHz-WLAN, pulsiert bei aktiver Verbindung die LED an D25 (GPIO 25)
 *            per Hardware-PWM (LEDC) und stellt ein lokales Web-UI-Dashboard fuer
 *            Maximalhelligkeit, Geschwindigkeit, Modus und WLAN-Telemetrie bereit.
 * Hardware:  ESP32 DevKit V1 (ESP32-D0WD-V3, 3,3-V-Logik, CH340 USB-UART)
 * Pinbelegung:
 *   D25 (GPIO 25) -> Vorwiderstand (100 Ohm) -> blaue LED Anode (+)
 *   GND           -> blaue LED Kathode (-)
 */

#include <ESPmDNS.h>
#include <WebServer.h>
#include <WiFi.h> // Offizielle WiFi-Bibliothek des ESP32 Arduino Core
#include <esp_wifi.h>
#include <math.h> // Fuer cosf() zur weichen Helligkeitskurve

#include "web_ui.h"

const uint8_t LED_PIN = 25;                    // GPIO 25 / D25 (DAC1-Pin, betrieben per Hardware-PWM)
const uint32_t PWM_FREQ_HZ = 5000;             // 5 kHz Hardware-PWM (flimmerfrei)
const uint8_t PWM_RESOLUTION_BITS = 8;         // 8-Bit-Aufloesung (0..255)
const uint32_t PWM_MAX_DUTY = (1u << PWM_RESOLUTION_BITS) - 1u;
const unsigned long FADE_STEP_DELAY_MS = 15;   // Schrittweite (~66 Hz Update-Rate)
const float TWO_PI_F = 6.2831853f;

const uint8_t MIN_BRIGHTNESS_PCT = 5;
const uint8_t MAX_BRIGHTNESS_PCT = 100;
const unsigned long MIN_FADE_PERIOD_MS = 400;
const unsigned long MAX_FADE_PERIOD_MS = 5000;

const unsigned long SERIAL_BAUD = 115200;      // Standard-Baudrate fuer den ESP32
const unsigned long CONNECT_TIMEOUT_MS = 15000;
const unsigned long CHECK_INTERVAL_MS = 2000;
const size_t MAX_CRED_LEN = 64;
const char MDNS_HOSTNAME[] = "esp32-led";

enum class LedMode : uint8_t {
  Pulse = 0,
  Solid = 1,
  Off = 2
};

// Zugangsdaten und LED-Einstellungen werden ausschliesslich im RAM gehalten
String wifiSsid;
String wifiPass;
unsigned long lastCheckMs = 0;

LedMode ledMode = LedMode::Pulse;
uint8_t maxBrightnessPercent = 40;             // Startwert 40 % gegen zu helles Blenden
unsigned long fadePeriodMs = 2400;             // Standard-Zyklusdauer 2,4 s
uint32_t currentDuty = 0;

WebServer webServer(80);
bool webServerStarted = false;

uint32_t calcMaxDuty() {
  return static_cast<uint32_t>((static_cast<float>(PWM_MAX_DUTY) * maxBrightnessPercent / 100.0f) + 0.5f);
}

void setLedOff() {
  ledcWrite(LED_PIN, 0);
  currentDuty = 0;
}

void updateLedOutput(unsigned long now) {
  uint32_t maxDuty = calcMaxDuty();
  uint32_t duty = 0;

  if (ledMode == LedMode::Solid) {
    duty = maxDuty;
  } else if (ledMode == LedMode::Pulse) {
    float phase = static_cast<float>(now % fadePeriodMs) / static_cast<float>(fadePeriodMs);
    float wave = 0.5f * (1.0f - cosf(TWO_PI_F * phase));
    duty = static_cast<uint32_t>(wave * wave * static_cast<float>(maxDuty) + 0.5f);
  }

  ledcWrite(LED_PIN, duty);
  currentDuty = duty;
}

const char *ledModeToString(LedMode mode) {
  if (mode == LedMode::Solid) return "solid";
  if (mode == LedMode::Off) return "off";
  return "pulse";
}

String jsonEscape(const String &input) {
  String out;
  out.reserve(input.length() + 8);
  for (size_t i = 0; i < input.length(); ++i) {
    char c = input[i];
    if (c == '\\') {
      out += "\\\\";
    } else if (c == '"') {
      out += "\\\"";
    } else if (c == '\n') {
      out += "\\n";
    } else if (c == '\r') {
      out += "\\r";
    } else if (c == '\t') {
      out += "\\t";
    } else if (static_cast<uint8_t>(c) >= 0x20) {
      out += c;
    }
  }
  return out;
}

void getWifiPhyInfo(String &phyModeOut, String &bandwidthOut) {
  phyModeOut = "802.11";
  bandwidthOut = "20 MHz";

  wifi_ap_record_t apInfo;
  if (esp_wifi_sta_get_ap_info(&apInfo) == ESP_OK) {
    if (apInfo.phy_11n) {
      phyModeOut = "802.11 b/g/n";
    } else if (apInfo.phy_11g) {
      phyModeOut = "802.11 b/g";
    } else if (apInfo.phy_11b) {
      phyModeOut = "802.11 b";
    }
    if (apInfo.second != WIFI_SECOND_CHAN_NONE) {
      bandwidthOut = "40 MHz";
    }
  }
}

String buildStatusJson() {
  bool connected = (WiFi.status() == WL_CONNECTED);
  uint32_t maxDuty = calcMaxDuty();
  uint32_t dutyPercent = (PWM_MAX_DUTY > 0) ? ((currentDuty * 100u + (PWM_MAX_DUTY / 2u)) / PWM_MAX_DUTY) : 0u;

  String phyMode;
  String bandwidth;
  getWifiPhyInfo(phyMode, bandwidth);

  String json = "{";
  json += "\"connected\":" + String(connected ? "true" : "false") + ",";
  json += "\"mode\":\"" + String(ledModeToString(ledMode)) + "\",";
  json += "\"maxBrightness\":" + String(maxBrightnessPercent) + ",";
  json += "\"fadePeriodMs\":" + String(fadePeriodMs) + ",";
  json += "\"duty\":" + String(currentDuty) + ",";
  json += "\"maxDuty\":" + String(maxDuty) + ",";
  json += "\"dutyPercent\":" + String(dutyPercent) + ",";
  json += "\"pin\":" + String(LED_PIN) + ",";
  json += "\"ssid\":\"" + jsonEscape(connected ? WiFi.SSID() : wifiSsid) + "\",";
  json += "\"ip\":\"" + (connected ? WiFi.localIP().toString() : String("0.0.0.0")) + "\",";
  json += "\"gateway\":\"" + (connected ? WiFi.gatewayIP().toString() : String("0.0.0.0")) + "\",";
  json += "\"mac\":\"" + WiFi.macAddress() + "\",";
  json += "\"bssid\":\"" + (connected ? WiFi.BSSIDstr() : String("--")) + "\",";
  json += "\"rssi\":" + String(connected ? WiFi.RSSI() : -100) + ",";
  json += "\"channel\":" + String(connected ? WiFi.channel() : 0) + ",";
  json += "\"phyMode\":\"" + phyMode + "\",";
  json += "\"bandwidth\":\"" + bandwidth + "\",";
  json += "\"uptimeSec\":" + String(millis() / 1000UL) + ",";
  json += "\"freeHeap\":" + String(ESP.getFreeHeap());
  json += "}";
  return json;
}

void handleRoot() {
  webServer.sendHeader("Cache-Control", "no-store");
  webServer.send_P(200, "text/html; charset=utf-8", INDEX_HTML);
}

void handleApiStatus() {
  webServer.sendHeader("Cache-Control", "no-store");
  webServer.send(200, "application/json", buildStatusJson());
}

void handleApiConfig() {
  if (webServer.hasArg("maxBrightness")) {
    long val = webServer.arg("maxBrightness").toInt();
    if (val < MIN_BRIGHTNESS_PCT) val = MIN_BRIGHTNESS_PCT;
    if (val > MAX_BRIGHTNESS_PCT) val = MAX_BRIGHTNESS_PCT;
    maxBrightnessPercent = static_cast<uint8_t>(val);
  }

  if (webServer.hasArg("fadePeriodMs")) {
    long val = webServer.arg("fadePeriodMs").toInt();
    if (val < static_cast<long>(MIN_FADE_PERIOD_MS)) val = MIN_FADE_PERIOD_MS;
    if (val > static_cast<long>(MAX_FADE_PERIOD_MS)) val = MAX_FADE_PERIOD_MS;
    fadePeriodMs = static_cast<unsigned long>(val);
  }

  if (webServer.hasArg("mode")) {
    String m = webServer.arg("mode");
    m.trim();
    if (m.equalsIgnoreCase("solid")) {
      ledMode = LedMode::Solid;
    } else if (m.equalsIgnoreCase("off")) {
      ledMode = LedMode::Off;
    } else if (m.equalsIgnoreCase("pulse")) {
      ledMode = LedMode::Pulse;
    }
  }

  if (WiFi.status() == WL_CONNECTED) {
    updateLedOutput(millis());
  } else {
    setLedOff();
  }

  webServer.sendHeader("Cache-Control", "no-store");
  webServer.send(200, "application/json", buildStatusJson());
}

void handleApiSpeedtest() {
  static const size_t TOTAL_BYTES = 131072; // 128 KB Testpaket
  static const size_t CHUNK_BYTES = 1024;
  static uint8_t chunk[CHUNK_BYTES];
  static bool initialized = false;
  if (!initialized) {
    for (size_t i = 0; i < CHUNK_BYTES; ++i) {
      chunk[i] = static_cast<uint8_t>(i & 0xFF);
    }
    initialized = true;
  }

  webServer.setContentLength(TOTAL_BYTES);
  webServer.sendHeader("Cache-Control", "no-store");
  webServer.send(200, "application/octet-stream", "");

  WiFiClient client = webServer.client();
  size_t remaining = TOTAL_BYTES;
  while (remaining > 0 && client.connected()) {
    size_t toSend = remaining < CHUNK_BYTES ? remaining : CHUNK_BYTES;
    size_t written = client.write(chunk, toSend);
    if (written == 0) {
      delay(1);
    } else {
      remaining -= written;
    }
    yield();
  }
}

void startWebServices() {
  if (!webServerStarted) {
    webServer.on("/", HTTP_GET, handleRoot);
    webServer.on("/api/status", HTTP_GET, handleApiStatus);
    webServer.on("/api/config", HTTP_POST, handleApiConfig);
    webServer.on("/api/speedtest", HTTP_GET, handleApiSpeedtest);
    webServer.begin();
    webServerStarted = true;
  }

  MDNS.end();
  bool mdnsOk = MDNS.begin(MDNS_HOSTNAME);
  if (mdnsOk) {
    MDNS.addService("http", "tcp", 80);
  }

  Serial.print(F("Web-UI erreichbar unter: http://"));
  Serial.print(WiFi.localIP());
  Serial.println(F("/"));
  if (mdnsOk) {
    Serial.print(F("Alternativ per mDNS:     http://"));
    Serial.print(MDNS_HOSTNAME);
    Serial.println(F(".local/"));
  }
}

void drainSerialInput() {
  delay(20);
  while (Serial.available() > 0) {
    Serial.read();
  }
}

String readLineFromSerial() {
  String line;
  while (true) {
    while (Serial.available() == 0) {
      delay(10);
    }

    int raw = Serial.read();
    if (raw < 0) {
      continue;
    }

    char c = static_cast<char>(raw);
    if (c == '\r') {
      // Optionales '\n' bei CRLF konsumieren, damit der naechste Prompt nicht uebersprungen wird
      unsigned long waitStart = millis();
      while (Serial.available() == 0 && (millis() - waitStart) < 20) {
        delay(1);
      }
      if (Serial.available() > 0 && Serial.peek() == '\n') {
        Serial.read();
      }
      break;
    }
    if (c == '\n') {
      break;
    }
    if (c == '\b' || c == 0x7F) {
      if (line.length() > 0) {
        line.remove(line.length() - 1);
      }
      continue;
    }
    if (static_cast<uint8_t>(c) < 0x20) {
      continue;
    }
    if (line.length() < MAX_CRED_LEN) {
      line += c;
    }
  }
  return line;
}

void promptCredentials() {
  drainSerialInput();

  while (true) {
    Serial.println();
    Serial.println(F("WLAN-SSID eingeben:"));
    wifiSsid = readLineFromSerial();
    if (wifiSsid.length() > 0) {
      break;
    }
    Serial.println(F("Fehler: Die SSID darf nicht leer sein."));
  }

  Serial.println(F("WLAN-Passwort eingeben (leer lassen fuer offenes WLAN):"));
  wifiPass = readLineFromSerial();

  Serial.print(F("SSID uebernommen: "));
  Serial.println(wifiSsid);
  if (wifiPass.length() > 0) {
    Serial.print(F("Passwort: *** ("));
    Serial.print(wifiPass.length());
    Serial.println(F(" Zeichen, nur im RAM)"));
  } else {
    Serial.println(F("Passwort: (leer - offenes WLAN, nur im RAM)"));
  }
}

bool connectWithCurrentCredentials() {
  setLedOff(); // LED waehrend des Verbindungsaufbaus sicher aus
  WiFi.disconnect(false, false);
  delay(100);

  if (wifiPass.length() > 0) {
    WiFi.begin(wifiSsid.c_str(), wifiPass.c_str());
  } else {
    WiFi.begin(wifiSsid.c_str(), nullptr);
  }

  uint8_t result = WiFi.waitForConnectResult(CONNECT_TIMEOUT_MS);
  return result == WL_CONNECTED;
}

void requestAndConnectInitial() {
  while (true) {
    promptCredentials();
    Serial.print(F("Verbinde mit \""));
    Serial.print(wifiSsid);
    Serial.println(F("\" (2,4 GHz)..."));

    if (connectWithCurrentCredentials()) {
      updateLedOutput(millis());
      Serial.println(F("WLAN verbunden! Status-LED an D25 (GPIO 25) pulsiert per PWM."));
      Serial.print(F("IP-Adresse: "));
      Serial.println(WiFi.localIP());
      Serial.print(F("Signalstaerke (RSSI): "));
      Serial.print(WiFi.RSSI());
      Serial.println(F(" dBm"));
      startWebServices();
      Serial.println(F("Hinweis: 'neu' eingeben, um andere Zugangsdaten abzufragen."));
      lastCheckMs = millis();
      return;
    }

    setLedOff();
    Serial.print(F("Verbindung fehlgeschlagen (Status: "));
    Serial.print(WiFi.status());
    Serial.println(F("). Bitte SSID/Passwort und 2,4-GHz-Netz pruefen."));
  }
}

void setup() {
  ledcAttach(LED_PIN, PWM_FREQ_HZ, PWM_RESOLUTION_BITS); // Hardware-PWM (LEDC) an D25 (GPIO 25)
  setLedOff();                                           // Definiert den Startzustand eindeutig auf AUS

  Serial.begin(SERIAL_BAUD);
  delay(400);

  // Verhindert dauerhaftes Speichern von SSID/Passwort im NVS-Flash
  WiFi.mode(WIFI_STA);
  WiFi.persistent(false);
  WiFi.disconnect(false, true);

  Serial.println();
  Serial.println(F("=== ESP32 DevKit V1: WLAN-Status-LED (PWM an D25 + Web-UI) ==="));
  Serial.println(F("Zugangsdaten & Dashboard-Werte bleiben nur im RAM."));

  requestAndConnectInitial();
}

void loop() {
  if (webServerStarted) {
    webServer.handleClient();
  }

  if (Serial.available() > 0) {
    String cmd = readLineFromSerial();
    cmd.trim();
    if (cmd.equalsIgnoreCase("neu")) {
      Serial.println(F("Verwerfe aktuelle Zugangsdaten im RAM..."));
      wifiSsid = "";
      wifiPass = "";
      setLedOff();
      MDNS.end();
      WiFi.disconnect(false, true);
      requestAndConnectInitial();
      return;
    }
  }

  unsigned long now = millis();
  if (WiFi.status() == WL_CONNECTED) {
    updateLedOutput(now);
  } else {
    setLedOff();
    if (now - lastCheckMs >= CHECK_INTERVAL_MS) {
      lastCheckMs = now;
      Serial.println(F("WLAN getrennt -> LED AUS. Versuche automatischen Reconnect..."));
      if (connectWithCurrentCredentials()) {
        updateLedOutput(millis());
        Serial.print(F("WLAN wieder verbunden (IP: "));
        Serial.print(WiFi.localIP());
        Serial.println(F(") -> LED aktiv."));
        startWebServices();
      }
    }
  }

  delay(FADE_STEP_DELAY_MS);
}

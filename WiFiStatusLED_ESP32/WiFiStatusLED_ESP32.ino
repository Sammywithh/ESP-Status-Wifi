/*
 * Projekt:   WLAN-Status-LED fuer ESP32 DevKit V1 (30-Pin, USB-C)
 * Funktion:  Fragt WLAN-SSID und Passwort ueber den Seriellen Monitor (115200 Baud)
 *            ab (nur im RAM, keine Speicherung im Flash), verbindet sich mit einem
 *            2,4-GHz-WLAN und pulsiert bei aktiver Verbindung die LED an D25 (GPIO 25)
 *            per Hardware-PWM (LEDC) weich hell und dunkel (bei Abbruch wieder AUS).
 * Hardware:  ESP32 DevKit V1 (ESP32-D0WD-V3, 3,3-V-Logik, CH340 USB-UART)
 * Pinbelegung:
 *   D25 (GPIO 25) -> Vorwiderstand (100 Ohm) -> blaue LED Anode (+)
 *   GND           -> blaue LED Kathode (-)
 */

#include <WiFi.h> // Offizielle WiFi-Bibliothek des ESP32 Arduino Core
#include <math.h> // Fuer cosf() zur weichen Helligkeitskurve

const uint8_t LED_PIN = 25;                    // GPIO 25 / D25 (DAC1-Pin, betrieben per Hardware-PWM)
const uint32_t PWM_FREQ_HZ = 5000;             // 5 kHz Hardware-PWM (flimmerfrei)
const uint8_t PWM_RESOLUTION_BITS = 8;         // 8-Bit-Aufloesung (0..255)
const uint32_t PWM_MAX_DUTY = (1u << PWM_RESOLUTION_BITS) - 1u;
const unsigned long FADE_PERIOD_MS = 2400;     // Dauer eines vollstaendigen Hell-Dunkel-Zyklus
const unsigned long FADE_STEP_DELAY_MS = 15;   // Schrittweite (~66 Hz Update-Rate)
const float TWO_PI_F = 6.2831853f;

const unsigned long SERIAL_BAUD = 115200;      // Standard-Baudrate fuer den ESP32
const unsigned long CONNECT_TIMEOUT_MS = 15000;
const unsigned long CHECK_INTERVAL_MS = 2000;
const size_t MAX_CRED_LEN = 64;

// Zugangsdaten werden ausschliesslich im RAM gehalten (kein NVS/Flash)
String wifiSsid;
String wifiPass;
unsigned long lastCheckMs = 0;

void setLedOff() {
  ledcWrite(LED_PIN, 0);
}

void updateLedBreathing(unsigned long now) {
  float phase = static_cast<float>(now % FADE_PERIOD_MS) / static_cast<float>(FADE_PERIOD_MS);
  float wave = 0.5f * (1.0f - cosf(TWO_PI_F * phase));
  uint32_t duty = static_cast<uint32_t>(wave * wave * static_cast<float>(PWM_MAX_DUTY) + 0.5f);
  ledcWrite(LED_PIN, duty);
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
      updateLedBreathing(millis());
      Serial.println(F("WLAN verbunden! Status-LED an D25 (GPIO 25) pulsiert per PWM."));
      Serial.print(F("IP-Adresse: "));
      Serial.println(WiFi.localIP());
      Serial.print(F("Signalstaerke (RSSI): "));
      Serial.print(WiFi.RSSI());
      Serial.println(F(" dBm"));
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
  Serial.println(F("=== ESP32 DevKit V1: WLAN-Status-LED (PWM an D25) ==="));
  Serial.println(F("Zugangsdaten werden nicht gespeichert (nur RAM)."));

  requestAndConnectInitial();
}

void loop() {
  if (Serial.available() > 0) {
    String cmd = readLineFromSerial();
    cmd.trim();
    if (cmd.equalsIgnoreCase("neu")) {
      Serial.println(F("Verwerfe aktuelle Zugangsdaten im RAM..."));
      wifiSsid = "";
      wifiPass = "";
      setLedOff();
      WiFi.disconnect(false, true);
      requestAndConnectInitial();
      return;
    }
  }

  unsigned long now = millis();
  if (WiFi.status() == WL_CONNECTED) {
    updateLedBreathing(now);
  } else {
    setLedOff();
    if (now - lastCheckMs >= CHECK_INTERVAL_MS) {
      lastCheckMs = now;
      Serial.println(F("WLAN getrennt -> LED AUS. Versuche automatischen Reconnect..."));
      if (connectWithCurrentCredentials()) {
        updateLedBreathing(millis());
        Serial.print(F("WLAN wieder verbunden (IP: "));
        Serial.print(WiFi.localIP());
        Serial.println(F(") -> LED pulsiert."));
      }
    }
  }

  delay(FADE_STEP_DELAY_MS);
}

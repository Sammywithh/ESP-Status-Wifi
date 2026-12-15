/*
 * Projekt:   WLAN-Status-LED fuer Arduino Nano 33 IoT
 * Funktion:  Verbindet sich mit einem 2,4-GHz-WLAN, schaltet bei aktiver
 *            Verbindung eine externe LED ein und bei Abbruch wieder aus.
 * Hardware:  Arduino Nano 33 IoT (SAMD21, 3,3-V-Logik, u-blox NINA-W102)
 * Pinbelegung:
 *   D2  -> Vorwiderstand (100 Ohm) -> blaue LED Anode (+)
 *   GND -> blaue LED Kathode (-)
 */

#include <WiFiNINA.h> // Offizielle Bibliothek fuer das integrierte NINA-W102-Funkmodul

// Konfiguration (an das eigene 2,4-GHz-WLAN anpassen)
const char WIFI_SSID[] = "Kerberos RD Monitoring";    // Netzwerkname (nur 2,4 GHz moeglich)
const char WIFI_PASS[] = 'YxCvBnM1"3$5&7(9='; // WPA/WPA2-Passwort des Netzwerks
const uint8_t LED_PIN  = 2;                    // Digitalpin D2 fuer die externe Status-LED

void setup() {
  pinMode(LED_PIN, OUTPUT);   // Konfiguriert D2 als 3,3-V-Ausgang (SAMD21 max. 7 mA)
  digitalWrite(LED_PIN, LOW); // Definiert den Startzustand eindeutig auf AUS
}

void loop() {
  int status = WiFi.status(); // Liest den aktuellen Verbindungsstatus per SPI vom NINA-Modul

  if (status != WL_CONNECTED) {
    digitalWrite(LED_PIN, LOW);                // Schaltet die LED bei fehlender Verbindung sofort aus
    WiFi.disconnect();                         // Bereinigt moegliche haengende Zustaende im Funkmodul
    status = WiFi.begin(WIFI_SSID, WIFI_PASS); // Baut Verbindung auf (blockiert intern bis ca. 10 s)
  }

  digitalWrite(LED_PIN, status == WL_CONNECTED ? HIGH : LOW); // Spiegelt den Status direkt an der LED
  delay(2000); // Entlastet den internen SPI-Bus zwischen zwei Statuspruefungen
}

# WLAN-Status-LED für das ESP32 DevKit V1 (30-Pin, USB-C)

Diese Anleitung beschreibt Aufbau, Berechnung und Programmierung einer externen blauen WLAN-Status-LED am **ESP32 DevKit V1 (30-Pin-Variante mit USB-C und CH340)**. Sie ergänzt die Hauptanleitung für den Arduino Nano 33 IoT in [README.md](README.md).

Der zugehörige Sketch [WiFiStatusLED_ESP32.ino](WiFiStatusLED_ESP32/WiFiStatusLED_ESP32.ino) nutzt die offizielle `WiFi`-Bibliothek des ESP32 Arduino Core und speichert **keine** Zugangsdaten in der Datei oder im Flash-Speicher. Stattdessen werden **WLAN-SSID** und **WLAN-Passwort** nach jedem Start über den **Seriellen Monitor (115200 Baud)** abgefragt und ausschließlich im **RAM** gehalten. Bei stehender 2,4-GHz-Verbindung schaltet der ESP32 Pin `D2` (`GPIO 2`) ein und bei einem Verbindungsabbruch automatisch wieder aus.

---

## 1. Stückliste und elektrische Dimensionierung

### Benötigte Bauteile

| Menge | Bauteil | Hinweis |
| :--- | :--- | :--- |
| 1 | ESP32 DevKit V1 (30-Pin, USB-C) | ESP32-D0WD-V3 (3,3-V-Logik), 4 MB Flash, CH340 USB-UART, Onboard-LED `D2` |
| 1 | LED, 5 mm (blau) | InGaN-LED mit typischer Flussspannung $U_F \approx 2{,}8\,\text{V}$ bis $3{,}2\,\text{V}$ (typ. $3{,}0\,\text{V}$) |
| 1 | Schichtwiderstand 100 Ω | 0,25 W (1/4 W), Toleranz 1 % oder 5 % |
| 1 | Steckbrett (Breadboard) | Mini oder Half-Size (mindestens 30 Spalten; bei breiten 1,1"-Klonen ggf. zwei Steckbretter) |
| 2 | Steckbrücken (Jumper-Kabel) | Male-to-Male (z. B. Rot für Signal, Schwarz für GND) |
| 1 | USB-C-Datenkabel | Muss Datenleitungen enthalten (kein reines Ladekabel) |

### Berechnung des Vorwiderstands (blaue LED an 3,3 V am ESP32)

Der **ESP32-Mikrocontroller** arbeitet wie der Arduino Nano 33 IoT mit **3,3 V Logikspannung** an seinen GPIO-Pins. Im Unterschied zum SAMD21 (max. 7 mA) empfiehlt Espressif für ESP32-GPIOs einen dauerhaften Ausgangsstrom von höchstens **12 mA** (Standard-Treiberstärke bis 20 mA, absolutes Maximum 40 mA). Da blaue LEDs eine hohe Flussspannung besitzen ($U_F \approx 2{,}8\,\text{V}$ bis $3{,}2\,\text{V}$), bleibt auch beim ESP32 am Vorwiderstand nur eine kleine Spannungsdifferenz übrig.

Die Grundlage bildet das Ohmsche Gesetz:

$$R = \frac{U_{\text{GPIO}} - U_F}{I_{\text{LED}}}$$

Für den unteren Grenzfall einer blauen LED ($U_F = 2{,}7\,\text{V}$) und die empfohlene Dauerbelastung von $I_{\text{empf, max}} = 12\,\text{mA}$ ergibt sich der minimal empfohlene Vorwiderstand:

$$R_{\text{min}} = \frac{3{,}3\,\text{V} - 2{,}7\,\text{V}}{0{,}012\,\text{A}} = \frac{0{,}6\,\text{V}}{0{,}012\,\text{A}} = 50\,\Omega$$

Damit alle Bauteile zwischen Berufsschul-Aufbau (Nano 33 IoT) und Heimaufbau identisch bleiben, wird ebenfalls der Normwert **100 Ω** gewählt. Bei einer typischen blauen LED ($U_F = 3{,}0\,\text{V}$) ergibt sich damit genau ein gut sichtbarer Zielstrom von **3 mA**:

$$R = \frac{3{,}3\,\text{V} - 3{,}0\,\text{V}}{0{,}003\,\text{A}} = \frac{0{,}3\,\text{V}}{0{,}003\,\text{A}} = 100\,\Omega$$

Prüfung des realen Stroms mit einem **100-Ω-Widerstand** (Farbcode 4-Ring: Braun, Schwarz, Braun, Gold):

- Bei $U_F = 3{,}0\,\text{V}$ fließen durch die externe LED exakt **3,0 mA**.
- Bei einer etwas niedrigeren Flussspannung von $U_F = 2{,}8\,\text{V}$ fließen **5,0 mA**.
- Im Extremfall ($U_F = 2{,}7\,\text{V}$ und $-5\,\%$ Widerstandstoleranz, also $95\,\Omega$) fließen **6,3 mA** in die externe LED.
- Auf dem ESP32 DevKit V1 hängt zusätzlich die blaue Onboard-LED `D2` (mit eigenem Vorwiderstand auf der Platine, ca. **1 mA bis 2 mA**) parallel an `GPIO 2`. Der gesamte Pin-Strom liegt damit typischerweise bei **4 mA bis 8 mA** und bleibt weit unter dem 12-mA-Richtwert.
- Bei Exemplaren mit hoher Flussspannung ($U_F = 3{,}2\,\text{V}$) fließen rund **1,0 mA**, sodass die externe LED noch sichtbar glimmt, aber merklich dunkler bleibt.
- Die Verlustleistung im Widerstand beträgt selbst im Grenzfall nur $P = I^2 \cdot R \approx 4{,}0\,\text{mW}$. Ein üblicher 0,25-W-Widerstand (250 mW) reicht problemlos aus.

Betreibe die blaue LED trotz der geringen Spannungsdifferenz **niemals ohne Vorwiderstand** direkt an `D2`. Schon eine leicht niedrigere reale Flussspannung ($2{,}7\,\text{V}$ bis $2{,}9\,\text{V}$) würde sonst ungebremst einen zu hohen Strom ziehen und den GPIO-Ausgang sowie die LED gefährden. Falls eine einzelne blaue LED eine ungewöhnlich hohe Flussspannung ($U_F \ge 3{,}3\,\text{V}$) besitzt und kaum leuchtet, hilft ein anderes Exemplar mit $U_F \le 3{,}1\,\text{V}$ oder eine kleine Transistorstufe (NPN/MOSFET) an `VIN` (5 V).

### Referenzwerte für weitere LED-Typen bei 3,3 V

| LED-Farbe / Typ                   | Typische $U_F$  | Empfohlener Widerstand | Resultierender Strom          | Bemerkung                                                |
| :-------------------------------- | :-------------- | :--------------------- | :---------------------------- | :------------------------------------------------------- |
| **Blau (Standard, hier genutzt)** | 2,8 V bis 3,2 V | **100 Ω**              | 1,0 mA bis 5,0 mA (typ. 3 mA) | Sicher unter 12 mA, Helligkeit hängt stärker von $U_F$ ab |
| Rot (Standard)                    | 1,8 V bis 2,0 V | 330 Ω                  | 3,9 mA bis 4,5 mA             | Hohe Spannungsreserve, konstante Helligkeit              |
| Gelb / Grün (Standard)            | 2,0 V bis 2,2 V | 330 Ω                  | 3,3 mA bis 3,9 mA             | Ebenfalls problemlos mit 330 Ω betreibbar                |
| Rot / Grün (Low-Current)          | 1,8 V bis 2,0 V | 680 Ω bis 820 Ω        | ca. 1,8 mA bis 2,2 mA         | Für 2-mA-LEDs optimiert                                  |

---

## 2. Verdrahtungsplan und Schaltplan

### Verdrahtungsplan (Breadboard-Ansicht)

![Breadboard-Verdrahtungsplan für ESP32 DevKit V1 mit 100-Ohm-Vorwiderstand und blauer Status-LED](images/breadboard-aufbau-esp32.png)

### Elektrischer Schaltplan (Schematic)

![Vereinfachter elektrischer Schaltplan der externen blauen Status-LED an ESP32 Pin D2 (GPIO 2) und GND mit 100-Ohm-Vorwiderstand](images/schaltplan-esp32.png)

### Pinbelegung und Polarität der LED

| ESP32 DevKit V1 | Verbunden mit | Hinweis |
| :--- | :--- | :--- |
| `D2` (`GPIO 2`) | Vorwiderstand `R1` (100 Ω) -> LED-Anode (`+`) | Digitaler Ausgang (3,3 V bei `HIGH`), steuert zugleich die Onboard-LED `D2` |
| `GND` | LED-Kathode (`-`) | Gemeinsames Massepotenzial |

Orientiere dich beim Stecken immer am **Pin-Aufdruck auf der Platine**: Auf dieser 30-Pin-USB-C-Variante liegen auf der unteren Stiftleiste (USB-C-Buchse links) von links nach rechts die Pins `3V3`, `GND`, `D15`, `D2`, `D4`, `D16` usw. Achte auf folgende Besonderheiten dieses Boards:

- **Polarität der LED:** Die **Anode (+)** ist am längeren Anschlussbein erkennbar, die **Kathode (-)** am kürzeren Bein sowie an der abgeflachten Kante am Kunststoffrand des LED-Gehäuses.
- **Onboard-LED `D2`:** Da `GPIO 2` direkt mit der blauen Onboard-LED `D2` verbunden ist, leuchtet diese immer synchron mit der externen LED. So lässt sich die Funktion auch schon vor dem Stecken auf dem Steckbrett prüfen.
- **Strapping-Pin `GPIO 2`:** `GPIO 2` wird beim Booten/Flashen als Strapping-Pin ausgewertet und muss beim Wechsel in den Bootloader auf `LOW` liegen bzw. floaten dürfen. Weil die LED hier gegen `GND` geschaltet ist (Active-HIGH), zieht sie den Pin beim Start nicht auf `HIGH` und stört das Flashen nicht.
- **Breadboard-Breite:** Das verwendete schmale 30-Pin-DevKit (1,0 Zoll Reihenabstand) lässt auf einem Standard-Steckbrett mindestens auf einer Seite eine Kontaktreihe frei (hier Reihe `a`). Sollte ein sehr breites Board die Reihen `a` bis `j` komplett abdecken, nutze zwei zusammengesteckte Mini-Breadboards oder Female-to-Male-Jumperkabel direkt auf den Stiftleisten.

---

## 3. Programmcode

Der vollständige Sketch liegt im Ordner `WiFiStatusLED_ESP32/` unter [WiFiStatusLED_ESP32/WiFiStatusLED_ESP32.ino](WiFiStatusLED_ESP32/WiFiStatusLED_ESP32.ino). Er kommt ohne externe Zusatzbibliotheken aus und verwendet ausschließlich `WiFi.h` aus dem ESP32 Arduino Core.

Durch `WiFi.persistent(false)` und `WiFi.disconnect(false, true)` beim Start werden **weder SSID noch Passwort im NVS-Flash gespeichert** – die Zugangsdaten liegen nach der Abfrage im Seriellen Monitor ausschließlich im flüchtigen Arbeitsspeicher (RAM) und sind nach jedem Neustart oder `EN`-Reset wieder gelöscht.

```cpp
/*
 * Projekt:   WLAN-Status-LED fuer ESP32 DevKit V1 (30-Pin, USB-C)
 * Funktion:  Fragt WLAN-SSID und Passwort ueber den Seriellen Monitor (115200 Baud)
 *            ab (nur im RAM, keine Speicherung im Flash), verbindet sich mit einem
 *            2,4-GHz-WLAN, schaltet bei aktiver Verbindung die LED an D2 (GPIO 2)
 *            ein und bei Verbindungsabbruch wieder aus.
 * Hardware:  ESP32 DevKit V1 (ESP32-D0WD-V3, 3,3-V-Logik, CH340 USB-UART)
 * Pinbelegung:
 *   D2 (GPIO 2) -> Vorwiderstand (100 Ohm) -> blaue LED Anode (+)
 *   GND         -> blaue LED Kathode (-)
 */

#include <WiFi.h> // Offizielle WiFi-Bibliothek des ESP32 Arduino Core

const uint8_t LED_PIN = 2;                    // GPIO 2 / D2 (externe LED + Onboard-LED D2 parallel)
const unsigned long SERIAL_BAUD = 115200;     // Standard-Baudrate fuer den ESP32
const unsigned long CONNECT_TIMEOUT_MS = 15000;
const unsigned long CHECK_INTERVAL_MS = 2000;
const size_t MAX_CRED_LEN = 64;

// Zugangsdaten werden ausschliesslich im RAM gehalten (kein NVS/Flash)
String wifiSsid;
String wifiPass;
unsigned long lastCheckMs = 0;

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
  digitalWrite(LED_PIN, LOW); // LED waehrend des Verbindungsaufbaus sicher aus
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
      digitalWrite(LED_PIN, HIGH);
      Serial.println(F("WLAN verbunden! Status-LED D2 (GPIO 2) ist EIN."));
      Serial.print(F("IP-Adresse: "));
      Serial.println(WiFi.localIP());
      Serial.print(F("Signalstaerke (RSSI): "));
      Serial.print(WiFi.RSSI());
      Serial.println(F(" dBm"));
      Serial.println(F("Hinweis: 'neu' eingeben, um andere Zugangsdaten abzufragen."));
      lastCheckMs = millis();
      return;
    }

    digitalWrite(LED_PIN, LOW);
    Serial.print(F("Verbindung fehlgeschlagen (Status: "));
    Serial.print(WiFi.status());
    Serial.println(F("). Bitte SSID/Passwort und 2,4-GHz-Netz pruefen."));
  }
}

void setup() {
  pinMode(LED_PIN, OUTPUT);   // Konfiguriert GPIO 2 (D2) als 3,3-V-Ausgang
  digitalWrite(LED_PIN, LOW); // Definiert den Startzustand eindeutig auf AUS

  Serial.begin(SERIAL_BAUD);
  delay(400);

  // Verhindert dauerhaftes Speichern von SSID/Passwort im NVS-Flash
  WiFi.mode(WIFI_STA);
  WiFi.persistent(false);
  WiFi.disconnect(false, true);

  Serial.println();
  Serial.println(F("=== ESP32 DevKit V1: WLAN-Status-LED ==="));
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
      digitalWrite(LED_PIN, LOW);
      WiFi.disconnect(false, true);
      requestAndConnectInitial();
      return;
    }
  }

  unsigned long now = millis();
  if (now - lastCheckMs >= CHECK_INTERVAL_MS) {
    lastCheckMs = now;

    if (WiFi.status() != WL_CONNECTED) {
      digitalWrite(LED_PIN, LOW);
      Serial.println(F("WLAN getrennt -> LED AUS. Versuche automatischen Reconnect..."));
      if (connectWithCurrentCredentials()) {
        digitalWrite(LED_PIN, HIGH);
        Serial.print(F("WLAN wieder verbunden (IP: "));
        Serial.print(WiFi.localIP());
        Serial.println(F(") -> LED EIN."));
      }
    } else {
      digitalWrite(LED_PIN, HIGH);
    }
  }

  delay(50);
}
```

---

## 4. Einrichtung in der Arduino IDE, Flashen und Funktionstest

### Schritt-für-Schritt-Einrichtung

1. Öffne in der Arduino IDE (Version 2.x empfohlen) die Einstellungen (*Datei -> Voreinstellungen*) und trage bei **Zusätzliche Boardverwalter-URLs** folgende URL ein:
   `https://dl.espressif.com/dl/package_esp32_index.json`
2. Öffne den **Boardverwalter** (*Werkzeuge -> Board -> Boardverwalter*), suche nach `esp32` und installiere **esp32** von **Espressif Systems** (enthält bereits die `WiFi`-Bibliothek).
3. Öffne `WiFiStatusLED_ESP32/WiFiStatusLED_ESP32.ino`. Es müssen **keine** WLAN-Daten im Quelltext eingetragen werden.
4. Verbinde das ESP32 DevKit V1 über ein USB-C-Datenkabel mit dem Rechner. Unter Linux ist der CH340-Treiber (`ch341`) bereits im Kernel enthalten und der Port erscheint als `/dev/ttyUSB0`; unter Windows ggf. den CH340-Treiber von WCH installieren (`COMx`).
5. Wähle unter *Werkzeuge -> Board -> esp32* den Eintrag **DOIT ESP32 DEVKIT V1** (alternativ **ESP32 Dev Module**) und unter *Werkzeuge -> Port* den erkannten Port (`/dev/ttyUSB0` bzw. `COMx`).
6. Klicke auf **Hochladen** (Pfeil-Symbol). Sollte der Upload bei `Connecting........` stehenbleiben, halte die **BOOT**-Taste gedrückt, bis die Fortschrittsanzeige startet.

### Funktionstest

1. Öffne direkt nach dem Hochladen den **Seriellen Monitor** (*Werkzeuge -> Serieller Monitor*).
2. Stelle unten rechts **115200 Baud** und als Zeilenende **Neue Zeile (NL)** oder **Sowohl NL als auch CR** ein.
3. Falls der Starttext bereits vor dem Öffnen durchgelaufen ist, drücke kurz die **EN**-Taste auf dem ESP32-Board. Im Fenster erscheint:
   `=== ESP32 DevKit V1: WLAN-Status-LED ===` und `WLAN-SSID eingeben:`
4. Gib den Namen deines **2,4-GHz-WLANs** ein und bestätige mit **Enter**. Gib danach auf die zweite Aufforderung dein **WLAN-Passwort** ein (bei einem offenen WLAN ohne Passwort einfach direkt **Enter** drücken).
5. Nach erfolgreicher Verbindung (typischerweise 2 bis 8 Sekunden) meldet der Serielle Monitor `WLAN verbunden! Status-LED D2 (GPIO 2) ist EIN.` sowie die bezogene IP-Adresse – gleichzeitig leuchten die externe blaue LED und die Onboard-LED `D2` dauerhaft.
6. Trenne zum Gegenprüfen kurz das WLAN (z. B. Test-Hotspot am Smartphone ausschalten). Die LED erlischt innerhalb von etwa 2 Sekunden. Schalte das WLAN anschließend wieder ein: Der ESP32 verbindet sich mit den im RAM gehaltenen Daten selbstständig neu und schaltet die LED wieder ein.
7. Drücke zum Abschluss die **EN**-Taste (Reset) oder sende im Seriellen Monitor `neu`: Der ESP32 verwirft die Zugangsdaten und fragt erneut nach SSID und Passwort – im Flash wurde nichts gespeichert.

### Typische Fehlerquellen

- Das Funkmodul des ESP32 unterstützt ausschließlich **2,4-GHz-WLAN** (802.11 b/g/n). Ein reines 5-GHz-Netzwerk wird nicht gefunden, sodass die Verbindung mit einem Fehlerstatus abbricht und erneut abgefragt wird.
- Reagiert der Sketch nach dem Drücken von **Enter** im Seriellen Monitor nicht auf deine Eingabe, steht das Zeilenende-Menü meist auf *Kein Zeilenende*. Stelle **Neue Zeile (NL)** oder **Sowohl NL als auch CR** sowie **115200 Baud** ein (sonst erscheinen nur unleserliche Zeichen).
- Taucht unter `/dev/ttyUSB*` bzw. `COMx` kein Port auf, obwohl die rote/blaue `PWR`-LED leuchtet, fehlt dem USB-C-Kabel oft die Datenleitung (reines Ladekabel) oder unter Linux fehlt dem Benutzer die Berechtigung für die Gruppe `dialout`.
- Bricht das Flashen mit `Failed to connect to ESP32` ab, schließt ein gleichzeitig geöffneter Serieller Monitor oder ein fehlender Auto-Reset die Schnittstelle. Halte beim Start von `Connecting...` kurz die **BOOT**-Taste gedrückt (und tippe ggf. einmal **EN** an).
- Leuchtet beim Testen zwar die Onboard-LED `D2`, die externe blaue LED auf dem Steckbrett bleibt jedoch dunkel, prüfe zuerst die **Polarität** (Anode an `R1`, Kathode an `GND`), den Widerstandswert (**100 Ω** statt z. B. 1 kΩ oder 10 kΩ) und den festen Sitz in der richtigen Pinreihe (`D2`, nicht `D15` oder `D4`).

---

## 5. Erweiterung (Branch `feat/esp32-pwm-dimming`): Helligkeits-Pulsieren (PWM) & DAC-Pins

Auf diesem separaten Branch (`feat/esp32-pwm-dimming`) bleiben die Abschnitte 1 bis 4 unverändert nutzbar, während der Sketch [WiFiStatusLED_ESP32.ino](WiFiStatusLED_ESP32/WiFiStatusLED_ESP32.ino) so erweitert wurde, dass die blaue Status-LED bei aktiver WLAN-Verbindung nicht nur statisch leuchtet, sondern über einen variablen Ausgangspin **weich hell und dunkel pulsiert** („Breathing“-Effekt).

### Pins mit variabler Spannung bzw. Helligkeit am ESP32 DevKit V1 (`ESP32-D0WD-V3`)

Beim ESP32 gibt es zwei unterschiedliche Mechanismen für variable Ausgangssignale:

1. **Echte Analog-DAC-Pins (`0 V` bis `3,3 V`, 8-Bit über `dacWrite()`):**
   - **`D25` (`GPIO 25`)** – DAC-Kanal 1 (obere Stiftleiste, 8. Pin von links)
   - **`D26` (`GPIO 26`)** – DAC-Kanal 2 (obere Stiftleiste, 7. Pin von links)
   - *Elektrotechnik-Hinweis:* Der interne ESP32-DAC gibt zwar echte Gleichspannung zwischen `0 V` und `3,3 V` aus, ist aber ungepuffert (nicht für direkte LED-Lasten gedacht). Zudem beginnt eine blaue LED ($U_F \approx 2{,}8\,\text{V}$ bis $3{,}2\,\text{V}$) erst oberhalb von rund `2,6 V` (DAC-Wert `> 200`) zu leuchten, sodass der sichtbare Dimmbereich per `dacWrite()` sehr schmal wäre.

2. **Hardware-PWM-Pins (`LEDC`, `0 %` bis `100 %` Tastverhältnis):**
   - Für stufenloses LED-Dimmen schaltet das **LEDC-Hardware-PWM-Modul** den Pin mit `5 kHz` zwischen `0 V` und `3,3 V`, sodass auch blaue LEDs den gesamten Bereich von `0 %` (aus) bis `100 %` (volle Helligkeit) gleichmäßig durchlaufen.
   - **Geeignete freie PWM-Pins auf diesem Board:** **`D25`**, **`D26`**, `D27`, `D32`, `D33`, `D13`, `D14`, `D16`, `D17`, `D18`, `D19`, `D21`, `D22`, `D23`, `D4` sowie `D2` (inkl. Onboard-LED).
   - **Ungeeignet für PWM-Ausgabe:** `D34`, `D35`, `VN` (`GPIO 39`) und `VP` (`GPIO 36`) sind reine Eingänge (*Input-only* ohne Ausgangstreiber); `RX0` (`GPIO 3`) und `TX0` (`GPIO 1`) werden für den Seriellen Monitor benötigt; `D12` (`GPIO 12`) ist ein kritischer Boot-Strapping-Pin.
   - Da **`D25` (`GPIO 25`)** sowohl DAC- als auch Hardware-PWM-fähig ist, wird die LED auf diesem Branch an `D25` angeschlossen und mit Hardware-PWM betrieben.

### Geänderte Pinbelegung auf diesem Branch

![Breadboard-Verdrahtungsplan für ESP32 DevKit V1 mit PWM-LED an D25](images/breadboard-aufbau-esp32-d25.png)

| ESP32 DevKit V1 | Verbunden mit | Hinweis |
| :--- | :--- | :--- |
| `D25` (`GPIO 25`) | Vorwiderstand `R1` (100 Ω) -> LED-Anode (`+`) | DAC1-Pin, per Hardware-PWM (`5 kHz`, 8-Bit) angesteuert |
| `GND` | LED-Kathode (`-`) | Gemeinsames Massepotenzial |

Zum Umrüsten gegenüber Abschnitt 2 muss lediglich das rote Signalkabel von `D2` auf **`D25`** auf der oberen Stiftleiste umgesteckt werden (`100-Ω`-Vorwiderstand, blaue LED und `GND` bleiben gleich). Auf einem Standard-Steckbrett (10 innere Reihen `a–e` und `f–j`) deckt das breite 30-Pin-ESP32-DevKit-V1 **9 von 10 Reihen** ab: Steckt das Board in den Reihen `a` bis `i`, bleibt oben genau noch Reihe `j` frei (ideal für `D25` und `GND`); steckt es in `b` bis `j`, bleibt unten genau Reihe `a` frei (wie in Abschnitt 2 für `D2` und `GND`). Auf der oberen Stiftleiste (USB-C-Buchse links) liegen die Pins von links nach rechts in der Reihenfolge: `VIN`, `GND`, `D13`, `D12`, `D14`, `D27`, `D26`, **`D25`**, `D33`, `D32`, `D35`, `D34`, `VN`, `VP`, `EN`.

### Funktionsweise & anpassbare Parameter im Sketch

Der Sketch nutzt die aktuelle **ESP32-Core-3.x-LEDC-API** (`ledcAttach(LED_PIN, PWM_FREQ_HZ, PWM_RESOLUTION_BITS)` und `ledcWrite(LED_PIN, duty)`). Solange `WiFi.status() == WL_CONNECTED` gilt, berechnet `updateLedOutput()` alle `15 ms` über eine Kosinus-Welle mit quadratischer Gammakorrektur den aktuellen PWM-Wert (begrenzt durch die eingestellte Maximalhelligkeit). Bei Verbindungsabbruch geht die LED sofort auf `0` (aus); die RAM-only-Serial-Abfrage (`115200 Baud`, `neu`-Befehl, automatischer Reconnect) bleibt identisch erhalten.

```cpp
const uint8_t LED_PIN = 25;                    // GPIO 25 / D25 (DAC1-Pin, betrieben per Hardware-PWM)
const uint32_t PWM_FREQ_HZ = 5000;             // 5 kHz Hardware-PWM (flimmerfrei)
const uint8_t PWM_RESOLUTION_BITS = 8;         // 8-Bit-Aufloesung (0..255)
const uint32_t PWM_MAX_DUTY = (1u << PWM_RESOLUTION_BITS) - 1u;
const unsigned long FADE_STEP_DELAY_MS = 15;   // Schrittweite (~66 Hz Update-Rate)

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
```

---

## 6. Web-UI-Dashboard (Helligkeit, Geschwindigkeit, Modus & WLAN-Telemetrie)

Auf Branch `feat/esp32-pwm-dimming` stellt der ESP32 nach erfolgreicher WLAN-Anmeldung zusätzlich ein kompaktes, vollständig offline auf dem Chip liegendes **Web-UI-Dashboard** ([web_ui.h](WiFiStatusLED_ESP32/web_ui.h)) auf Port `80` bereit. Damit lassen sich maximale Helligkeit, Pulsier-Geschwindigkeit und Modus direkt vom Desktop-Browser aus live steuern.

### Aufruf im Browser

1. Öffne nach dem Verbindungsaufbau die im Seriellen Monitor ausgegebene Adresse:
   - `http://<ESP32-IP>/` (z. B. `http://192.168.178.42/`)
   - oder per mDNS: `http://esp32-led.local/`
2. Wie die WLAN-Zugangsdaten bleiben auch die Dashboard-Einstellungen **ausschließlich im RAM**. Nach einem Reset startet das Board augenschonend mit **`40 %` Maximalhelligkeit**, **`2,40 s` Zyklusdauer** und dem Modus **`Pulsieren`**.

### Funktionen des Dashboards

- **LED-Steuerung:**
  - **Modus:** Umschalten zwischen `Pulsieren`, `Dauerlicht` und `Aus`.
  - **Maximale Helligkeit (`5 %` bis `100 %`):** Begrenzt den oberen PWM-Wert (`maxDuty`), sodass die blaue LED auch im dunklen Raum nicht blendet.
  - **Pulsier-Geschwindigkeit (`5,0 s` langsam bis `0,4 s` schnell):** Passt die Zyklusdauer des Auf- und Abblendens live an.
  - **Live-Vorschau:** Zeigt den aktuellen PWM-Pegel (`%` und `0–255`) sowie eine animierte LED-Vorschau.
- **WLAN-Eigenschaften & Durchsatz:**
  - Live-Anzeige von **SSID**, **Signalstärke (RSSI in dBm + Qualität in %)**, **WLAN-Standard & Kanal/Bandbreite** (`802.11 b/g/n`, `20/40 MHz`), **IP-Adresse & Gateway**, **ESP32-MAC & AP-BSSID**, **Live-Latenz (RTT in ms)**, **Laufzeit** und **freiem Heap (KB)**.
  - **Durchsatz-Test (`128 KB`):** Misst per Knopfdruck die reale Übertragungsrate vom ESP32 zum Desktop-Browser (`Mbit/s` und `KB/s`).

### HTTP-Endpunkte

| Methode & Pfad | Beschreibung |
| :--- | :--- |
| `GET /` | Liefert das HTML/CSS/JS-Dashboard aus dem ESP32-Flash (`PROGMEM`). |
| `GET /api/status` | Liefert aktuellen LED-Status und WLAN-Telemetrie als JSON. |
| `POST /api/config` | Übernimmt `maxBrightness` (`5..100`), `fadePeriodMs` (`400..5000`) und `mode` (`pulse`/`solid`/`off`) live in den RAM. |
| `GET /api/speedtest` | Streamt `128 KB` (`131072` Bytes) zur Messung des realen WLAN-Datendurchsatzes. |


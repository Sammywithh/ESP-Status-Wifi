# WLAN-Status-LED für den Arduino Nano 33 IoT

Diese Anleitung beschreibt Aufbau, Berechnung und Programmierung einer externen blauen WLAN-Status-LED am **Arduino Nano 33 IoT**. Der zugehörige Sketch [WiFiStatusLED.ino](WiFiStatusLED/WiFiStatusLED.ino) nutzt ausschließlich die offizielle `WiFiNINA`-Bibliothek, verbindet das Board mit einem 2,4-GHz-WLAN, schaltet die LED bei stehender Verbindung ein und schaltet sie bei einem Verbindungsabbruch automatisch wieder aus.

---

## 1. Stückliste und elektrische Dimensionierung

### Benötigte Bauteile

| Menge | Bauteil | Hinweis |
| :--- | :--- | :--- |
| 1 | Arduino Nano 33 IoT | SAMD21G18A (3,3-V-Logik) mit u-blox NINA-W102 |
| 1 | LED, 5 mm (blau) | InGaN-LED mit typischer Flussspannung $U_F \approx 2{,}8\,\text{V}$ bis $3{,}2\,\text{V}$ (typ. $3{,}0\,\text{V}$) |
| 1 | Schichtwiderstand 100 Ω | 0,25 W (1/4 W), Toleranz 1 % oder 5 % |
| 1 | Steckbrett (Breadboard) | Mini oder Half-Size (mindestens 30 Spalten) |
| 2 | Steckbrücken (Jumper-Kabel) | Male-to-Male (z. B. Rot für Signal, Schwarz für GND) |
| 1 | Micro-USB-Datenkabel | Muss Datenleitungen enthalten (kein reines Ladekabel) |

### Berechnung des Vorwiderstands (blaue LED an 3,3 V und max. 7 mA am SAMD21)

Im Gegensatz zu klassischen 5-V-Boards wie dem Arduino Uno arbeitet der **SAMD21-Mikrocontroller** des Arduino Nano 33 IoT strikt mit **3,3 V Logikspannung** und darf pro GPIO-Pin mit höchstens **7 mA** belastet werden. Gleichzeitig besitzen blaue LEDs eine deutlich höhere Flussspannung ($U_F \approx 2{,}8\,\text{V}$ bis $3{,}2\,\text{V}$) als rote LEDs, sodass am Vorwiderstand nur noch eine kleine Spannungsdifferenz abfällt.

Die Grundlage bildet das Ohmsche Gesetz:

$$R = \frac{U_{\text{GPIO}} - U_F}{I_{\text{LED}}}$$

Für den unteren Grenzfall einer blauen LED bei kleinem Betriebsstrom ($U_F = 2{,}7\,\text{V}$) und das absolute Stromlimit von $I_{\text{max}} = 7\,\text{mA}$ ergibt sich der minimal zulässige Vorwiderstand:

$$R_{\text{min}} = \frac{3{,}3\,\text{V} - 2{,}7\,\text{V}}{0{,}007\,\text{A}} = \frac{0{,}6\,\text{V}}{0{,}007\,\text{A}} \approx 85{,}7\,\Omega$$

Für den regulären Betrieb mit einer typischen blauen LED ($U_F = 3{,}0\,\text{V}$) und einem gut sichtbaren Zielstrom von **3 mA** (moderne blaue InGaN-LEDs leuchten bereits bei 2 mA bis 3 mA kräftig) ergibt sich genau der Normwert **100 Ω**:

$$R = \frac{3{,}3\,\text{V} - 3{,}0\,\text{V}}{0{,}003\,\text{A}} = \frac{0{,}3\,\text{V}}{0{,}003\,\text{A}} = 100\,\Omega$$

Prüfung des realen Stroms mit einem **100-Ω-Widerstand** (Farbcode 4-Ring: Braun, Schwarz, Braun, Gold):

- Bei $U_F = 3{,}0\,\text{V}$ fließen exakt **3,0 mA**.
- Bei einer etwas niedrigeren Flussspannung von $U_F = 2{,}8\,\text{V}$ fließen **5,0 mA**.
- Im Extremfall ($U_F = 2{,}7\,\text{V}$ und $-5\,\%$ Widerstandstoleranz, also $95\,\Omega$) fließen **6,3 mA**. Der Strom bleibt sicher unter dem 7-mA-Limit des SAMD21.
- Bei Exemplaren mit hoher Flussspannung ($U_F = 3{,}2\,\text{V}$) fließen rund **1,0 mA**, sodass die LED noch sichtbar glimmt, aber merklich dunkler bleibt.
- Die Verlustleistung im Widerstand beträgt selbst im Grenzfall nur $P = I^2 \cdot R \approx 4{,}0\,\text{mW}$. Ein üblicher 0,25-W-Widerstand (250 mW) reicht problemlos aus.

Betreibe die blaue LED trotz der geringen Spannungsdifferenz **niemals ohne Vorwiderstand** direkt an `D2`. Schon eine leicht niedrigere reale Flussspannung ($2{,}7\,\text{V}$ bis $2{,}9\,\text{V}$) würde sonst ungebremst deutlich mehr als 7 mA ziehen und den Ausgangspin gefährden. Falls eine einzelne blaue LED eine ungewöhnlich hohe Flussspannung ($U_F \ge 3{,}3\,\text{V}$) besitzt und kaum leuchtet, hilft entweder ein anderes Exemplar mit $U_F \le 3{,}1\,\text{V}$ oder eine kleine Transistorstufe (NPN/MOSFET) an 5 V.

### Referenzwerte für weitere LED-Typen bei 3,3 V

| LED-Farbe / Typ                   | Typische $U_F$  | Empfohlener Widerstand | Resultierender Strom          | Bemerkung                                                |
| :-------------------------------- | :-------------- | :--------------------- | :---------------------------- | :------------------------------------------------------- |
| **Blau (Standard, hier genutzt)** | 2,8 V bis 3,2 V | **100 Ω**              | 1,0 mA bis 5,0 mA (typ. 3 mA) | Sicher unter 7 mA, Helligkeit hängt stärker von $U_F$ ab |
| Rot (Standard)                    | 1,8 V bis 2,0 V | 330 Ω                  | 3,9 mA bis 4,5 mA             | Hohe Spannungsreserve, konstante Helligkeit              |
| Gelb / Grün (Standard)            | 2,0 V bis 2,2 V | 330 Ω                  | 3,3 mA bis 3,9 mA             | Ebenfalls problemlos mit 330 Ω betreibbar                |
| Rot / Grün (Low-Current)          | 1,8 V bis 2,0 V | 680 Ω bis 820 Ω        | ca. 1,8 mA bis 2,2 mA         | Für 2-mA-LEDs optimiert                                  |

---

## 2. Verdrahtungsplan und Schaltplan

### Verdrahtungsplan (Breadboard-Ansicht)

![Breadboard-Verdrahtungsplan für Arduino Nano 33 IoT mit 100-Ohm-Vorwiderstand und blauer Status-LED](images/breadboard-aufbau.png)

### Elektrischer Schaltplan (Schematic)

![Vereinfachter elektrischer Schaltplan der externen blauen Status-LED an Pin D2 und GND mit 100-Ohm-Vorwiderstand](images/schaltplan.png)

### Pinbelegung und Polarität der LED

| Arduino Nano 33 IoT | Verbunden mit | Hinweis |
| :--- | :--- | :--- |
| `D2` | Vorwiderstand `R1` (100 Ω) -> LED-Anode (`+`) | Digitaler Ausgang (3,3 V bei `HIGH`) |
| `GND` | LED-Kathode (`-`) | Gemeinsames Massepotenzial |

Orientiere dich beim Stecken immer am **Pin-Aufdruck auf der Platine** (`D2` und `GND` liegen auf dem realen Arduino Nano 33 IoT unmittelbar nebeneinander auf der digitalen Stiftleiste). Achte auf die Polung der LED: Die **Anode (+)** ist am längeren Anschlussbein erkennbar, die **Kathode (-)** am kürzeren Bein sowie an der abgeflachten Kante am Kunststoffrand des LED-Gehäuses.

---

## 3. Programmcode

Der vollständige Sketch liegt im Ordner `WiFiStatusLED/` unter [WiFiStatusLED/WiFiStatusLED.ino](WiFiStatusLED/WiFiStatusLED.ino). Er kommt ohne `Serial`-Ausgaben und ohne Hilfsbibliotheken aus. Passe vor dem Hochladen die Konstanten `WIFI_SSID` und `WIFI_PASS` an dein 2,4-GHz-Netzwerk an.

```cpp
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
const char WIFI_SSID[] = "DEINE_WLAN_SSID";    // Netzwerkname (nur 2,4 GHz moeglich)
const char WIFI_PASS[] = "DEIN_WLAN_PASSWORT"; // WPA/WPA2-Passwort des Netzwerks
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
```

---

## 4. Einrichtung in der Arduino IDE, Flashen und Funktionstest

### Schritt-für-Schritt-Einrichtung

1. Öffne in der Arduino IDE (Version 2.x empfohlen) den **Boardverwalter** (*Werkzeuge -> Board -> Boardverwalter*), suche nach `Arduino SAMD Boards` und installiere **Arduino SAMD Boards (32-bits ARM Cortex-M0+)** von Arduino.
2. Öffne den **Bibliotheksverwalter** (*Werkzeuge -> Bibliotheken verwalten*), suche nach `WiFiNINA` und installiere die offizielle Bibliothek **WiFiNINA** von Arduino.
3. Öffne `WiFiStatusLED/WiFiStatusLED.ino` und ersetze `DEINE_WLAN_SSID` sowie `DEIN_WLAN_PASSWORT` durch die Zugangsdaten deines 2,4-GHz-WLANs.
4. Verbinde den Arduino Nano 33 IoT über ein Micro-USB-Datenkabel mit dem Rechner. Wähle unter *Werkzeuge -> Board -> Arduino SAMD Boards* den Eintrag **Arduino NANO 33 IoT** und unter *Werkzeuge -> Port* den zugehörigen seriellen Port (`COMx` unter Windows, `/dev/ttyACMx` unter Linux, `/dev/cu.usbmodem...` unter macOS).
5. Klicke auf **Hochladen** (Pfeil-Symbol). Nach der Übertragung startet das Board automatisch neu.

### Funktionstest

1. Nach dem Neustart bleibt die externe blaue LED zunächst aus, während das NINA-W102-Modul die Verbindung aushandelt.
2. Sobald die Anmeldung am Router erfolgreich war (typischerweise nach 2 bis 8 Sekunden), leuchtet die LED dauerhaft auf.
3. Trenne zum Gegenprüfen kurz das WLAN (z. B. über einen Test-Hotspot am Smartphone oder durch Deaktivieren des 2,4-GHz-Netzes). Die LED muss innerhalb von etwa 2 Sekunden erlöschen.
4. Aktiviere das WLAN anschließend wieder. Das Board verbindet sich selbstständig neu und schaltet die LED wieder ein.

### Typische Fehlerquellen

- Das Funkmodul u-blox NINA-W102 unterstützt ausschließlich **2,4-GHz-WLAN** (802.11 b/g/n). Ein reines 5-GHz-Netzwerk wird nicht gefunden, sodass die LED dauerhaft aus bleibt.
- Taucht kein COM-Port auf, obwohl die grüne Power-LED am Board leuchtet, fehlt im verwendeten Micro-USB-Kabel meist die Datenleitung. Verwende ein voll beschaltetes **USB-Datenkabel**.
- Bleibt die blaue LED trotz aktiver Verbindung dunkel oder extrem schwach, prüfe zuerst die **Polarität** (Anode an `R1`, Kathode an `GND`), kontrolliere den Widerstandswert (100 Ω statt z. B. 1 kΩ oder 10 kΩ) und miss bei Bedarf die reale Flussspannung der LED.
- Kompilierfehler wie fehlende Makros (`NINA_GPIO0` oder `SPIWIFI`) entstehen, wenn versehentlich der klassische *Arduino Nano* (ATmega328P) statt **Arduino NANO 33 IoT** gewählt wurde.
- Sollte die Verbindung nach einem Router-Neustart wiederholt ausbleiben, aktualisiere die Firmware des NINA-Funkmoduls in der Arduino IDE über *Werkzeuge -> Firmware Updater*.

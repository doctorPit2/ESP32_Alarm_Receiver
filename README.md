# ESP32-S3 ALARM ESP-NOW EMPFÄNGER

Dieses Projekt empfängt Alarmmeldungen vom RFM12-Gateway via ESP-NOW und zeigt sie auf dem Serial Monitor an.

## Hardware

- **Board:** ESP32-S3-WROOM-1-N8R8 Development Board
- **Flash:** 8MB (N8)
- **PSRAM:** 8MB (R8)
- **USB:** CDC (USB Serial)

## Funktionen

✅ **ESP-NOW Empfang** - Empfängt Alarmmeldungen drahtlos  
✅ **Alarmtypen** - Unterstützt ALVO, ALHI, TAVO, TAHI, nixx, TOUT  
✅ **Farbige Ausgabe** - ANSI-Farben für bessere Lesbarkeit  
✅ **Verbindungsüberwachung** - Erkennt Verbindungsabbrüche  
✅ **Statistiken** - Zählt empfangene Nachrichten  
✅ **Heartbeat** - Zeigt alle 30s dass der Empfänger läuft  

## Alarmtypen

| Code   | Bedeutung                | Farbe     |
|--------|--------------------------|-----------|
| `ALVO` | 🚨 Alarm Vorne          | Rot       |
| `ALHI` | 🚨 Alarm Hinten         | Rot       |
| `TAVO` | 🚪 Tür auf Vorne        | Gelb      |
| `TAHI` | 🚪 Tür auf Hinten       | Gelb      |
| `nixx` | ✓ Heartbeat             | Grün      |
| `TOUT` | ⏱ Timeout (keine Daten) | Magenta   |

## Installation

### 1. Projekt kompilieren

```bash
cd ESP32_Alarm_Receiver
pio run
```

### 2. Hochladen

```bash
pio run --target upload
```

### 3. Serial Monitor öffnen

```bash
pio device monitor
```

## Konfiguration

### MAC-Adresse ermitteln

Beim ersten Start wird die MAC-Adresse des ESP32-S3 angezeigt:

```
✓ ESP32-S3 MAC-Adresse: XX:XX:XX:XX:XX:XX
```

### Sender konfigurieren

Diese MAC-Adresse muss im **ALARM_RFM69HCW** Projekt als Empfänger eingetragen werden:

Datei: `ESP32_Projekte/ALARM_RFM69HCW/src/main.cpp`

```cpp
// ESP-NOW Empfänger MAC-Adressen
uint8_t receiver1MAC[] = {0x28, 0x05, 0xA5, 0x27, 0xC5, 0x90}; // Cisterne Receiver
uint8_t receiver2MAC[] = {0x14, 0x33, 0x5C, 0x38, 0xD5, 0xD4}; // Meteo Receiver
uint8_t receiver3MAC[] = {0xXX, 0xXX, 0xXX, 0xXX, 0xXX, 0xXX}; // <-- Hier eintragen!
```

Dann im Sender einen dritten Peer hinzufügen (analog zu receiver1 und receiver2).

## Beispiel-Ausgabe

```
========================================
  ESP32-S3 ALARM ESP-NOW EMPFÄNGER
  Board: ESP32-S3-WROOM-1-N8R8
========================================

✓ ESP32-S3 MAC-Adresse: 34:85:18:12:34:56

========================================
   🎧 BEREIT! Warte auf Daten...
========================================

📡 Sender MAC: A0:B1:C2:D3:E4:F5 | 🕐 12345 ms | Typ: ✓ Heartbeat
📡 Sender MAC: A0:B1:C2:D3:E4:F5 | 🕐 24567 ms | Typ: 🚨 ALARM VORNE | ⏱ Dauer: 5 s
📡 Sender MAC: A0:B1:C2:D3:E4:F5 | 🕐 36789 ms | Typ: 🚪 TÜR AUF HINTEN
```

## Kommunikationsprotokoll

### Datenstruktur (ESP-NOW)

```cpp
typedef struct AlarmMessage {
  char alarmType[5];           // 4 Zeichen + NULL
  unsigned long timestamp;     // millis() vom Sender
  unsigned long alarmDuration; // Alarmdauer in Sekunden
} AlarmMessage;
```

### Paketgröße

- Gesamt: **13 Bytes**
- alarmType: 5 Bytes
- timestamp: 4 Bytes  
- alarmDuration: 4 Bytes

## Fehlerbehebung

### Problem: Keine Daten empfangen

**Ursache 1:** MAC-Adresse nicht im Sender eingetragen  
→ Lösung: MAC-Adresse im ALARM_RFM69HCW Projekt hinzufügen

**Ursache 2:** ESP-NOW nicht initialisiert  
→ Lösung: Neustart des ESP32-S3 (Reset-Taste)

**Ursache 3:** WiFi-Kanal unterschiedlich  
→ Lösung: Beide Geräte verwenden Kanal 0 (aktueller Kanal)

### Problem: Verbindung bricht ab

Die Meldung "VERBINDUNG UNTERBROCHEN" erscheint wenn 10 Sekunden keine Daten empfangen werden.

**Normal bei:**
- Sender ausgeschaltet
- Sender außer Reichweite
- Sender neu gestartet

**Abnormal bei:**
- Ständige Abbrüche → WiFi-Interferenzen prüfen

## Erweitungsmöglichkeiten

### 1. Display-Ausgabe

TFT-Display oder OLED anschließen und Alarme visuell anzeigen:

```cpp
#include <TFT_eSPI.h>
TFT_eSPI tft = TFT_eSPI();
// Im Callback: tft.println("ALARM!");
```

### 2. Buzzer/LED

Akustische und visuelle Alarme:

```cpp
#define BUZZER_PIN 12
#define LED_PIN 13

if (strcmp(msg.alarmType, "ALVO") == 0) {
  digitalWrite(LED_PIN, HIGH);
  tone(BUZZER_PIN, 2000, 500);
}
```

### 3. SD-Karte Logging

Alarme auf SD-Karte speichern:

```cpp
#include <SD.h>
File logFile = SD.open("/alarm.log", FILE_APPEND);
logFile.printf("%lu,%s,%lu\n", millis(), msg.alarmType, msg.alarmDuration);
logFile.close();
```

### 4. WiFi-Benachrichtigung

Bei Alarm Email oder Push-Nachricht senden:

```cpp
#include <HTTPClient.h>
// Bei ALVO/ALHI: HTTP POST an Benachrichtigungsdienst
```

### 5. MQTT Integration

Alarme an MQTT-Broker senden (z.B. Home Assistant):

```cpp
#include <PubSubClient.h>
client.publish("alarm/status", msg.alarmType);
```

## System-Architektur

```
[RFM12 Sender] -(434MHz)-> [ALARM_RFM69HCW] -(ESP-NOW)-> [ESP32-S3 Receiver]
                            (ESP32)                        (Dieser ESP32-S3)
```

## Pin-Verwendung

Der Empfänger benötigt **keine externen Pins** (nur USB für Stromversorgung und Serial Monitor).

Freie Pins für Erweiterungen:
- I2C: GPIO 8 (SDA), GPIO 9 (SCL)
- SPI: GPIO 10-13
- UART: GPIO 17 (TX), GPIO 18 (RX)
- Weitere GPIOs: 1-7, 14-21, 35-48

## Technische Details

### ESP-NOW

- **Reichweite:** ~50-100m (Sichtlinie)
- **Übertragungsrate:** ~1 Mbps
- **Latenz:** <5ms
- **Verschlüsselung:** Nicht aktiviert (kann bei Bedarf aktiviert werden)

### Speichernutzung

```
RAM:   ~50 KB / 512 KB (inkl. PSRAM 8 MB)
Flash: ~350 KB / 8 MB
```

## Lizenz

Dieses Projekt ist Teil der ESP32-Projekte von doctorPit2.

## Autor

doctorPit2 - Mai 2026

## Siehe auch

- [ALARM_RFM69HCW](../ALARM_RFM69HCW/README.md) - Der RFM12 Sender
- [Cisterne_ESP_NOW_Receiver](../Cisterne_ESP_NOW_Receiver/README.md) - Weiterer ESP-NOW Empfänger

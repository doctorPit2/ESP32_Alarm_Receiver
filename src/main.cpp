#include <Arduino.h>
#include <esp_now.h>
#include <esp_wifi.h>
#include <WiFi.h>

// ============================================================
// ESP32-S3 ALARM ESP-NOW EMPFÄNGER
// Board: ESP32-S3-WROOM-1-N8R8
// Empfängt Alarmmeldungen via ESP-NOW vom RFM12 Gateway
// ============================================================

// Datenstruktur für Alarmnachrichten (muss identisch mit Sender sein!)
typedef struct AlarmMessage {
  char alarmType[5];           // "ALVO", "ALHI", "TAVO", "TAHI", "nixx", "TOUT"
  unsigned long timestamp;     // millis() Zeitstempel vom Sender
  unsigned long alarmDuration; // Alarmdauer in Sekunden (0 wenn kein Alarm aktiv)
} AlarmMessage;

// Statistiken
unsigned long messagesReceived = 0;
unsigned long lastMessageTime = 0;
bool connectionActive = false;
  
// Zeitüberwachung
const unsigned long CONNECTION_TIMEOUT = 10000;  // 10 Sekunden ohne Nachricht = Verbindung verloren

// ANSI Color Codes für bessere Lesbarkeit
#define ANSI_RESET   "\033[0m"
#define ANSI_RED     "\033[1;31m"
#define ANSI_GREEN   "\033[1;32m"
#define ANSI_YELLOW  "\033[1;33m"
#define ANSI_BLUE    "\033[1;34m"
#define ANSI_MAGENTA "\033[1;35m"
#define ANSI_CYAN    "\033[1;36m"
#define ANSI_WHITE   "\033[1;37m"

// ESP-NOW Callback: Wird aufgerufen wenn Daten empfangen werden
void OnDataRecv(const uint8_t *mac_addr, const uint8_t *data, int data_len) {
  
  // DEBUG: Zeigt an dass die Callback-Funktion aufgerufen wurde
  Serial.println(ANSI_MAGENTA ">>> CALLBACK AUFGERUFEN! <<<" ANSI_RESET);
  
  // Verbindungsstatus aktualisieren
  if (!connectionActive) {
    Serial.println(ANSI_GREEN "========================================" ANSI_RESET);
    Serial.println(ANSI_GREEN "   ✓ VERBINDUNG HERGESTELLT" ANSI_RESET);
    Serial.println(ANSI_GREEN "========================================" ANSI_RESET);
    connectionActive = true;
  }
  
  lastMessageTime = millis();
  messagesReceived++;
  
  // MAC-Adresse des Senders anzeigen
  Serial.print(ANSI_CYAN "📡 Sender MAC: " ANSI_RESET);
  for (int i = 0; i < 6; i++) {
    Serial.printf("%02X", mac_addr[i]);
    if (i < 5) Serial.print(":");
  }
  Serial.print(" | ");
  
  // Zeitstempel
  Serial.printf(ANSI_BLUE "🕐 %lu ms" ANSI_RESET " | ", millis());
  
  // Datengröße prüfen
  if (data_len != sizeof(AlarmMessage)) {
    Serial.println(ANSI_RED "⚠ Fehlerhafte Datengröße!" ANSI_RESET);
    return;
  }
  
  // Daten kopieren
  AlarmMessage msg;
  memcpy(&msg, data, sizeof(msg));
  
  // Alarmtyp anzeigen mit entsprechender Farbe
  Serial.print(ANSI_WHITE "Typ: " ANSI_RESET);
  
  if (strcmp(msg.alarmType, "ALVO") == 0) {
    Serial.print(ANSI_RED "🚨 ALARM VORNE" ANSI_RESET);
  } 
  else if (strcmp(msg.alarmType, "ALHI") == 0) {
    Serial.print(ANSI_RED "🚨 ALARM HINTEN" ANSI_RESET);
  }
  else if (strcmp(msg.alarmType, "TAVO") == 0) {
    Serial.print(ANSI_YELLOW "🚪 TÜR AUF VORNE" ANSI_RESET);
  }
  else if (strcmp(msg.alarmType, "TAHI") == 0) {
    Serial.print(ANSI_YELLOW "🚪 TÜR AUF HINTEN" ANSI_RESET);
  }
  else if (strcmp(msg.alarmType, "nixx") == 0) {
    Serial.print(ANSI_GREEN "✓ Heartbeat" ANSI_RESET);
  }
  else if (strcmp(msg.alarmType, "TOUT") == 0) {
    Serial.print(ANSI_MAGENTA "⏱ Timeout (keine RFM12-Daten)" ANSI_RESET);
  }
  else {
    Serial.printf(ANSI_YELLOW "%s (unbekannt)" ANSI_RESET, msg.alarmType);
  }
  
  // Alarmdauer anzeigen (nur wenn > 0)
  if (msg.alarmDuration > 0) {
    Serial.printf(" | " ANSI_RED "⏱ Dauer: %lu s" ANSI_RESET, msg.alarmDuration);
  }
  
  Serial.println();
  
  // Statistik alle 100 Nachrichten
  if (messagesReceived % 100 == 0) {
    Serial.println(ANSI_CYAN "----------------------------------------" ANSI_RESET);
    Serial.printf(ANSI_CYAN "📊 Statistik: %lu Nachrichten empfangen" ANSI_RESET "\n", messagesReceived);
    Serial.println(ANSI_CYAN "----------------------------------------" ANSI_RESET);
  }
}

void setup() {
  Serial.begin(115200);
  delay(2000);  // ESP32-S3 USB-CDC braucht etwas Zeit
  
  Serial.println(ANSI_CYAN "========================================" ANSI_RESET);
  Serial.println(ANSI_CYAN "  ESP32-S3 ALARM ESP-NOW EMPFÄNGER" ANSI_RESET);
  Serial.println(ANSI_CYAN "  Board: ESP32-S3-WROOM-1-N8R8" ANSI_RESET);
  Serial.println(ANSI_CYAN "========================================" ANSI_RESET);
  Serial.println();
  
  // WiFi im STA Mode für ESP-NOW (ohne Verbindung zu Router)
  WiFi.mode(WIFI_STA);
  WiFi.disconnect();
  delay(100);
  
  // WiFi-Kanal explizit setzen (MUSS mit dem Sender übereinstimmen!)
  esp_wifi_set_channel(1, WIFI_SECOND_CHAN_NONE);
  
  Serial.print(ANSI_GREEN "✓ ESP32-S3 MAC-Adresse: " ANSI_RESET);
  Serial.println(WiFi.macAddress());
  
  // WiFi-Kanal anzeigen
  uint8_t channel;
  wifi_second_chan_t second;
  esp_wifi_get_channel(&channel, &second);
  Serial.printf(ANSI_GREEN "✓ WiFi-Kanal: %d" ANSI_RESET "\n", channel);
  Serial.println();
  
  Serial.println(ANSI_YELLOW "💡 Tipp: Diese MAC-Adresse muss im Sender" ANSI_RESET);
  Serial.println(ANSI_YELLOW "   (ALARM_RFM69HCW) als Empfänger eingetragen sein!" ANSI_RESET);
  Serial.println();
  
  // ESP-NOW initialisieren
  Serial.println(ANSI_YELLOW "⏳ Initialisiere ESP-NOW..." ANSI_RESET);
  esp_err_t initResult = esp_now_init();
  if (initResult != ESP_OK) {
    Serial.printf(ANSI_RED "❌ ESP-NOW Init Fehler! Error Code: 0x%X" ANSI_RESET "\n", initResult);
    Serial.println(ANSI_RED "   System wird neu gestartet..." ANSI_RESET);
    delay(3000);
    ESP.restart();
    return;
  }
  Serial.println(ANSI_GREEN "✓ ESP-NOW erfolgreich initialisiert" ANSI_RESET);
  
  // Callback für Datenempfang registrieren
  Serial.println(ANSI_YELLOW "⏳ Registriere Empfangs-Callback..." ANSI_RESET);
  esp_err_t callbackResult = esp_now_register_recv_cb(OnDataRecv);
  if (callbackResult != ESP_OK) {
    Serial.printf(ANSI_RED "❌ Callback Registrierung fehlgeschlagen! Error Code: 0x%X" ANSI_RESET "\n", callbackResult);
  } else {
    Serial.println(ANSI_GREEN "✓ Empfangs-Callback registriert" ANSI_RESET);
  }
  
  Serial.println();
  Serial.println(ANSI_GREEN "========================================" ANSI_RESET);
  Serial.println(ANSI_GREEN "   🎧 BEREIT! Warte auf Daten..." ANSI_RESET);
  Serial.println(ANSI_GREEN "========================================" ANSI_RESET);
  Serial.println();
  
  lastMessageTime = millis();
}

void loop() {
  
  // Verbindungsüberwachung
  unsigned long timeSinceLastMessage = millis() - lastMessageTime;
  
  // Wenn längere Zeit keine Nachricht, Warnung ausgeben
  if (connectionActive && timeSinceLastMessage > CONNECTION_TIMEOUT) {
    Serial.println();
    Serial.println(ANSI_YELLOW "========================================" ANSI_RESET);
    Serial.println(ANSI_YELLOW "   ⚠ VERBINDUNG UNTERBROCHEN" ANSI_RESET);
    Serial.printf(ANSI_YELLOW "   Keine Daten seit %lu s" ANSI_RESET "\n", timeSinceLastMessage / 1000);
    Serial.println(ANSI_YELLOW "========================================" ANSI_RESET);
    Serial.println();
    connectionActive = false;
  }
  
  // Heartbeat alle 30 Sekunden (zeigt dass der Empfänger läuft)
  static unsigned long lastHeartbeat = 0;
  if (millis() - lastHeartbeat > 30000) {
    lastHeartbeat = millis();
    Serial.println(ANSI_BLUE "💓 Empfänger läuft... (Heartbeat)" ANSI_RESET);
    Serial.printf(ANSI_BLUE "   Uptime: %lu s | Nachrichten: %lu" ANSI_RESET "\n", 
                  millis() / 1000, messagesReceived);
    Serial.printf(ANSI_BLUE "   MAC: %s | WiFi-Kanal: %d" ANSI_RESET "\n", 
                  WiFi.macAddress().c_str(), WiFi.channel());
  }
  
  delay(100);
}

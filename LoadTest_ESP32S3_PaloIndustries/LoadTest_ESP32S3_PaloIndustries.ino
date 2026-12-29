/*
  Load test - ESP32-S3-WROOM-1 board (Palo Industries)

  What it does:
    - connects the board to Wi-Fi and sends packets non-stop at maximum
      power (19.5 dBm), the worst case for the U2 regulator;
    - every 5 seconds prints: elapsed time, chip temperature, Wi-Fi signal
      (RSSI), transmit rate, free heap and, if enabled, the 3.3 V rail;
    - at startup prints why the board restarted and counts abnormal resets
      (brownout, watchdog, panic); the counters survive power cycles.

  Test conditions (see the project document): a weak Wi-Fi signal is the
  worst case for heat, because each packet keeps the radio on for longer.

  Arduino IDE settings: as in section 18.2 of the project document
  (ESP32S3 Dev Module, USB CDC On Boot Enabled, Flash 8MB, PSRAM Disabled).

  Before uploading, enter your network name and password below.
  Do not publish the sketch with your real password in it.
*/

#include <WiFi.h>
#include <WiFiUdp.h>
#include <Preferences.h>
#include "esp_system.h"

// ----------- Edit these -----------
const char *WIFI_SSID = "YOUR_NETWORK_NAME";
const char *WIFI_PASSWORD = "YOUR_NETWORK_PASSWORD";

const unsigned long TEST_DURATION_MIN = 15;   // length of the continuous transmission, in minutes

// Optional 3.3 V measurement: needs a divider made of two 10 kohm resistors
//   3V3 pin on J3 -> 10 kohm -> GPIO 1 -> 10 kohm -> GND
// then set this to true.
const bool MEASURE_3V3 = false;
const int MEASURE_PIN = 1;                    // GPIO 1 = ADC1, on header J4
// ----------------------------------

Preferences storage;
WiFiUDP udp;
uint8_t packet[1400];

unsigned long nPackets = 0;
unsigned long bytesLastInterval = 0;
unsigned long tStart = 0;
unsigned long tLastPrint = 0;
float maxTemp = 0;
int minMv = 100000;
int maxMv = 0;
bool connected = false;
bool testDone = false;
uint32_t abnormalResets = 0;               // abnormal resets counted so far (from storage)

const char *resetReasonText(esp_reset_reason_t r) {
  switch (r) {
    case ESP_RST_POWERON:   return "power-on or Reset button";
    case ESP_RST_EXT:       return "external reset pin";
    case ESP_RST_SW:        return "software restart";
    case ESP_RST_PANIC:     return "PROGRAM ERROR (panic)";
    case ESP_RST_INT_WDT:
    case ESP_RST_TASK_WDT:
    case ESP_RST_WDT:       return "HANG (watchdog)";
    case ESP_RST_DEEPSLEEP: return "wake-up from deep sleep";
    case ESP_RST_BROWNOUT:  return "SUPPLY DROP (brownout)";
    case ESP_RST_USB:       return "USB reset (upload)";
    case ESP_RST_JTAG:      return "JTAG reset";
    default:                return "unknown";
  }
}

void countReset() {
  esp_reset_reason_t r = esp_reset_reason();
  storage.begin("loadtest", false);
  uint32_t boots = storage.getUInt("boots", 0) + 1;
  uint32_t brownouts = storage.getUInt("brownouts", 0);
  uint32_t abnormal = storage.getUInt("abnormal", 0);
  if (r == ESP_RST_BROWNOUT) brownouts++;
  if (r == ESP_RST_BROWNOUT || r == ESP_RST_PANIC || r == ESP_RST_INT_WDT ||
      r == ESP_RST_TASK_WDT || r == ESP_RST_WDT) abnormal++;
  storage.putUInt("boots", boots);
  storage.putUInt("brownouts", brownouts);
  storage.putUInt("abnormal", abnormal);
  abnormalResets = abnormal;

  Serial.print("Last reset reason: ");
  Serial.println(resetReasonText(r));
  Serial.print("Boots counted: ");
  Serial.print(boots);
  Serial.print("  |  brownouts: ");
  Serial.print(brownouts);
  Serial.print("  |  abnormal resets in total: ");
  Serial.println(abnormal);
  if (abnormal > 0) {
    Serial.println(">>> Warning: the board has already restarted by itself at least once.");
  }
  Serial.println("(Type 'z' in the monitor to clear the counters.)");
}

void connectWiFi() {
  WiFi.mode(WIFI_STA);
  WiFi.setSleep(false);                     // radio always on: maximum consumption
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  Serial.print("Connecting to ");
  Serial.print(WIFI_SSID);
  unsigned long t0 = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - t0 < 20000) {
    delay(250);
    Serial.print(".");
  }
  Serial.println();
  connected = (WiFi.status() == WL_CONNECTED);
  if (connected) {
    WiFi.setTxPower(WIFI_POWER_19_5dBm);    // maximum power
    Serial.print("Connected. IP: ");
    Serial.print(WiFi.localIP());
    Serial.print("  router: ");
    Serial.println(WiFi.gatewayIP());
    udp.begin(12345);
  } else {
    Serial.println("Cannot connect: check the network name and password.");
    Serial.println("Falling back to continuous Wi-Fi scans (less transmission, but the test goes on).");
  }
}

void printStatus() {
  unsigned long sec = (millis() - tStart) / 1000;
  float t = temperatureRead();
  if (t > maxTemp) maxTemp = t;
  float kBs = bytesLastInterval / 1024.0 / 5.0;
  bytesLastInterval = 0;

  char line[200];
  snprintf(line, sizeof(line), "%3lu:%02lu  chip %.1f C (max %.1f)  RSSI %d dBm  %.0f kB/s  packets %lu  heap %u kB",
           sec / 60, sec % 60, t, maxTemp, connected ? WiFi.RSSI() : 0, kBs, nPackets,
           (unsigned)(ESP.getFreeHeap() / 1024));
  Serial.print(line);
  if (MEASURE_3V3 && maxMv > 0) {
    // the divider halves the voltage: multiply by 2
    Serial.print("  3V3 min ");
    Serial.print(minMv * 2 / 1000.0, 2);
    Serial.print(" V  max ");
    Serial.print(maxMv * 2 / 1000.0, 2);
    Serial.print(" V");
    minMv = 100000;
    maxMv = 0;
  }
  Serial.println();
}

void setup() {
  Serial.begin(115200);
  unsigned long t0 = millis();
  while (!Serial && millis() - t0 < 5000) delay(10);
  delay(500);

  Serial.println();
  Serial.println("==============================================");
  Serial.println(" ESP32-S3 load test - Palo Industries");
  Serial.println("==============================================");
  countReset();

  for (int i = 0; i < (int)sizeof(packet); i++) packet[i] = i & 0xFF;
  if (MEASURE_3V3) analogSetPinAttenuation(MEASURE_PIN, ADC_11db);

  connectWiFi();
  Serial.print("Continuous transmission for ");
  Serial.print(TEST_DURATION_MIN);
  Serial.println(" minutes. Check U2 (the regulator) now and then by touch or with a thermometer.");
  tStart = millis();
  tLastPrint = millis();
}

void loop() {
  if (Serial.available()) {
    char c = Serial.read();
    if (c == 'z') {
      storage.putUInt("boots", 0);
      storage.putUInt("brownouts", 0);
      storage.putUInt("abnormal", 0);
      abnormalResets = 0;
      Serial.println("Counters cleared.");
    }
  }

  if (!testDone) {
    if (connected && WiFi.status() == WL_CONNECTED) {
      // UDP packet to the router, port 9 ("discard"): it is simply dropped
      udp.beginPacket(WiFi.gatewayIP(), 9);
      udp.write(packet, sizeof(packet));
      if (udp.endPacket()) {
        nPackets++;
        bytesLastInterval += sizeof(packet);
      }
    } else {
      WiFi.scanNetworks();                  // fallback: continuous active scans
      WiFi.scanDelete();
    }

    if (MEASURE_3V3) {
      int mv = analogReadMilliVolts(MEASURE_PIN);
      if (mv < minMv) minMv = mv;
      if (mv > maxMv) maxMv = mv;
    }

    if (millis() - tStart > TEST_DURATION_MIN * 60UL * 1000UL) {
      testDone = true;
      printStatus();
      WiFi.disconnect(true);
      WiFi.mode(WIFI_OFF);
      Serial.println("----------------------------------------------");
      Serial.println(" Test finished, Wi-Fi off.");
      Serial.print(" Maximum chip temperature: ");
      Serial.print(maxTemp, 1);
      Serial.println(" C");
      if (abnormalResets == 0) {
        Serial.println(" The board did not restart during the test: the regulator handles the load.");
      } else {
        Serial.print(" WARNING: ");
        Serial.print(abnormalResets);
        Serial.println(" abnormal reset(s) recorded (see the reset reasons at startup).");
      }
      Serial.println("----------------------------------------------");
    }
  }

  if (!testDone && millis() - tLastPrint >= 5000) {
    tLastPrint = millis();
    printStatus();
  }
  delay(1);
}

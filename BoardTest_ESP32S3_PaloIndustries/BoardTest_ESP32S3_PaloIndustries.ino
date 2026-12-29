/*
  Board test - ESP32-S3-WROOM-1 board (Palo Industries)

  Checks: USB, chip, flash, PSRAM, chip temperature, shorts and solder
  bridges on the headers, Wi-Fi scan, Bluetooth LE scan, Boot button.

  Arduino IDE settings (Tools menu):
    Board:            ESP32S3 Dev Module
    USB CDC On Boot:  Enabled
    Flash Size:       8MB (64Mb)
    PSRAM:            Disabled
  Then open the Serial Monitor (any baud rate).

  IMPORTANT: do not connect anything to the headers during the test.
*/

#include <WiFi.h>
#include "esp_arduino_version.h"
#if ESP_ARDUINO_VERSION_MAJOR >= 4
#include <BLE.h>           // new BLE library of core 4.x
#else
#include <BLEDevice.h>     // BLE library of cores 2.x and 3.x
#include <BLEScan.h>
#endif
#if ESP_ARDUINO_VERSION_MAJOR >= 3
#include "esp_flash.h"
#endif

// Header GPIOs, in physical order from top to bottom (as on the silkscreen)
const int J3[] = {4, 5, 6, 7, 15, 16, 17, 18, 8, 3, 46, 9, 10, 11};               // GND, 3V3, EN are above these
const int J4[] = {1, 2, 42, 41, 40, 39, 38, 37, 36, 35, 45, 48, 47, 21, 14, 13, 12};
const int N_J3 = sizeof(J3) / sizeof(J3[0]);
const int N_J4 = sizeof(J4) / sizeof(J4[0]);

const int PIN_BOOT = 0;

int nPass = 0;
int nFail = 0;

void report(const char *name, bool ok, String details) {
  Serial.print(ok ? "[PASS] " : "[FAIL] ");
  Serial.print(name);
  Serial.print(": ");
  Serial.println(details);
  if (ok) {
    nPass++;
  } else {
    nFail++;
  }
}

void setAllPins(int mode) {
  for (int i = 0; i < N_J3; i++) pinMode(J3[i], mode);
  for (int i = 0; i < N_J4; i++) pinMode(J4[i], mode);
}

// ---------------- Tests ----------------

void testChip() {
  String s = String(ESP.getChipModel()) + " rev " + ESP.getChipRevision() +
             ", " + ESP.getChipCores() + " cores, " + ESP.getCpuFreqMHz() + " MHz";
  report("Chip", String(ESP.getChipModel()).indexOf("S3") >= 0, s);

  uint32_t flash = ESP.getFlashChipSize();
#if ESP_ARDUINO_VERSION_MAJOR >= 3
  uint32_t physical = 0;
  esp_flash_get_physical_size(NULL, &physical);
  flash = physical;
#endif
  report("Flash", flash == 8UL * 1024 * 1024, String(flash / 1024 / 1024) + " MB (expected 8 MB)");

  report("PSRAM", ESP.getPsramSize() == 0, String(ESP.getPsramSize()) + " bytes (the N8 has none)");

  float t = temperatureRead();
  report("Chip temperature", t > 0 && t < 80, String(t, 1) + " C");

  Serial.print("       Free heap: ");
  Serial.print(ESP.getFreeHeap() / 1024);
  Serial.println(" kB");
}

void testWiFi() {
  WiFi.mode(WIFI_STA);
  WiFi.disconnect();
  delay(100);
  Serial.print("       MAC: ");
  Serial.println(WiFi.macAddress());
  Serial.println("       Scanning for Wi-Fi networks...");
  int n = WiFi.scanNetworks();
  report("Wi-Fi", n > 0, String(n) + " networks found");
  for (int i = 0; i < n && i < 5; i++) {
    Serial.print("         ");
    Serial.print(WiFi.SSID(i));
    Serial.print("  ");
    Serial.print(WiFi.RSSI(i));
    Serial.println(" dBm");
  }
  WiFi.scanDelete();
  WiFi.mode(WIFI_OFF);
}

void testBLE() {
  Serial.println("       Scanning for Bluetooth devices (4 s)...");
#if ESP_ARDUINO_VERSION_MAJOR >= 4
  BTStatus st = BLE.begin("PaloIndustries-S3");
  if (!st) {
    report("Bluetooth", false, String("start failed: ") + st.toString());
    return;
  }
  BLEScan scan = BLE.getScan();
  scan.setActiveScan(true);
  scan.setInterval(100);
  scan.setWindow(99);
  scan.setFilterDuplicates(true);
  BLEScan::Results results = scan.startBlocking(4000);
  int n = results.size();
#else
  BLEDevice::init("PaloIndustries-S3");
  BLEScan *scan = BLEDevice::getScan();
  scan->setActiveScan(true);
  scan->setInterval(100);
  scan->setWindow(99);
#if ESP_ARDUINO_VERSION_MAJOR >= 3
  BLEScanResults *results = scan->start(4, false);
  int n = results->getCount();
#else
  BLEScanResults results = scan->start(4, false);
  int n = results.getCount();
#endif
  scan->clearResults();
#endif
  report("Bluetooth", true, String(n) + " devices found (0 is possible if nothing nearby is on)");
}

void testHeaders() {
  // 1) No pin may read HIGH with the pull-down: otherwise it is shorted to 3V3 or EN
  setAllPins(INPUT_PULLDOWN);
  delay(5);
  String high = "";
  for (int i = 0; i < N_J3; i++) if (digitalRead(J3[i]) == HIGH) high += String(J3[i]) + " ";
  for (int i = 0; i < N_J4; i++) if (digitalRead(J4[i]) == HIGH) high += String(J4[i]) + " ";
  report("Shorts to 3V3/EN", high == "", high == "" ? "none" : "pins reading high: " + high);

  // 2) No pin may read LOW with the pull-up: otherwise it is shorted to GND
  setAllPins(INPUT_PULLUP);
  delay(5);
  String low = "";
  for (int i = 0; i < N_J3; i++) if (digitalRead(J3[i]) == LOW) low += String(J3[i]) + " ";
  for (int i = 0; i < N_J4; i++) if (digitalRead(J4[i]) == LOW) low += String(J4[i]) + " ";
  report("Shorts to GND", low == "", low == "" ? "none" : "pins reading low: " + low);

  // 3) Solder bridges between adjacent pins: drive one pin high and read the next one
  String bridges = "";
  const int *lists[2] = {J3, J4};
  const int lengths[2] = {N_J3, N_J4};
  for (int h = 0; h < 2; h++) {
    for (int i = 0; i < lengths[h] - 1; i++) {
      int a = lists[h][i];
      int b = lists[h][i + 1];
      setAllPins(INPUT_PULLDOWN);
      pinMode(a, OUTPUT);
      digitalWrite(a, HIGH);
      delay(2);
      if (digitalRead(b) == HIGH) bridges += String(a) + "-" + String(b) + " ";
      digitalWrite(a, LOW);
      pinMode(a, INPUT_PULLDOWN);
    }
  }
  setAllPins(INPUT);
  report("Bridges between adjacent pins", bridges == "", bridges == "" ? "none" : "between: " + bridges);
}

void testBoot() {
  pinMode(PIN_BOOT, INPUT_PULLUP);
  Serial.println("       >>> Press the BOOT button within 10 seconds <<<");
  unsigned long t0 = millis();
  bool pressed = false;
  while (millis() - t0 < 10000) {
    if (digitalRead(PIN_BOOT) == LOW) {
      pressed = true;
      break;
    }
    delay(10);
  }
  report("Boot button (IO0)", pressed, pressed ? "read" : "not pressed or not working");
}

void runTests() {
  nPass = 0;
  nFail = 0;
  Serial.println();
  Serial.println("==============================================");
  Serial.println(" ESP32-S3 board test - Palo Industries");
  Serial.println("==============================================");
  report("USB", true, "if you can read this, USB works");
  testChip();
  testHeaders();
  testWiFi();
  testBLE();
  testBoot();
  Serial.println("----------------------------------------------");
  Serial.print(" Result: ");
  Serial.print(nPass);
  Serial.print(" PASS, ");
  Serial.print(nFail);
  Serial.println(" FAIL");
  Serial.println("----------------------------------------------");
  Serial.println(" Commands: r = repeat, p = test pins one at a time");
  Serial.println(" Press RESET: the board must restart from the beginning.");
}

void pinTest() {
  Serial.println("Pin test: each GPIO stays high for 1 s.");
  Serial.println("To see it, connect an LED with a 330 ohm resistor between the pin and GND.");
  const int *lists[2] = {J3, J4};
  const int lengths[2] = {N_J3, N_J4};
  for (int h = 0; h < 2; h++) {
    for (int i = 0; i < lengths[h]; i++) {
      int p = lists[h][i];
      Serial.print(h == 0 ? "  J3 GPIO " : "  J4 GPIO ");
      Serial.println(p);
      pinMode(p, OUTPUT);
      digitalWrite(p, HIGH);
      delay(1000);
      digitalWrite(p, LOW);
      pinMode(p, INPUT);
    }
  }
  Serial.println("Pin test finished.");
}

void setup() {
  Serial.begin(115200);
  unsigned long t0 = millis();
  while (!Serial && millis() - t0 < 5000) {
    delay(10);
  }
  delay(500);
  runTests();
}

void loop() {
  if (Serial.available()) {
    char c = Serial.read();
    if (c == 'r') runTests();
    if (c == 'p') pinTest();
  }
}

// ESP32 - Sinric Pro Fire Alert Integration
// Nhan tin hieu chay tu Arduino Uno va gui thong bao len Sinric Pro
#include <Arduino.h>
#include <WiFi.h>
#include <SinricPro.h>
#include <SinricProContactsensor.h>

#define WIFI_SSID         "Xom tro"
#define WIFI_PASS         "dongtienmadung"
#define APP_KEY           "8805937e-ec31-464e-888e-49e0674c9156"
#define APP_SECRET        "5947c8e2-2c61-480f-858a-cbe2bdf7e67d-c45995b7-902c-4159-ad64-69c6b4a6f833"
#define CONTACT_ID        "69e6c07952800e7ce36c1af7"

// --- KHAI BAO CHAN ---
// D4 tren ESP32 tuong ung voi GPIO4.
const int FIRE_INPUT_PIN = 4;

// --- BIEN TRANG THAI ---
bool rawFireState = false;
bool lastRawFireState = false;
bool debouncedFireState = false;
bool sinricConnected = false;
bool hasReportedState = false;
bool lastReportedFireState = false;

unsigned long lastWifiCheck = 0;
const unsigned long WIFI_CHECK_INTERVAL = 10000;  // 10 giay kiem tra WiFi
unsigned long lastDebounceTime = 0;
unsigned long lastPinLogTime = 0;
const unsigned long DEBOUNCE_DELAY = 500;  // 500ms debounce cho tin hieu chay

SinricProContactsensor &fireAlertContact = SinricPro[CONTACT_ID];

void printSystemState(const char *tag) {
  Serial.printf(
    "[%s] WiFi=%s, Sinric=%s, raw=%d, debounced=%d, IP=%s\n",
    tag,
    WiFi.status() == WL_CONNECTED ? "CONNECTED" : "DISCONNECTED",
    sinricConnected ? "CONNECTED" : "DISCONNECTED",
    rawFireState,
    debouncedFireState,
    WiFi.status() == WL_CONNECTED ? WiFi.localIP().toString().c_str() : "0.0.0.0"
  );
}

// --- HAM KET NOI WIFI ---
void setupWiFi() {
  Serial.println(F("[WiFi] Dang ket noi..."));
  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASS);

  unsigned long startAttempt = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - startAttempt < 10000) {
    delay(500);
    Serial.print(F("."));
  }

  Serial.println();

  if (WiFi.status() == WL_CONNECTED) {
    Serial.println(F("[WiFi] Da ket noi"));
    Serial.print(F("[WiFi] IP: "));
    Serial.println(WiFi.localIP());
  } else {
    Serial.println(F("[WiFi] Khong ket noi duoc"));
  }
}

// --- CHECK WIFI VA RECONNECT ---
void checkWiFiConnection() {
  if (WiFi.status() == WL_CONNECTED) {
    return;
  }

  Serial.println(F("[WiFi] Mat ket noi, dang thu ket noi lai..."));
  WiFi.disconnect(true, true);
  delay(500);
  WiFi.begin(WIFI_SSID, WIFI_PASS);
}

// Contact Sensor chi gui trang thai len cloud qua sendContactEvent().

void sendFireStateToSinric(bool fireDetected) {
  if (!sinricConnected) {
    Serial.println(F("[Sinric] Bo qua gui su kien: chua ket noi"));
    return;
  }

  if (hasReportedState && fireDetected == lastReportedFireState) {
    Serial.printf(
      "[Sinric] Bo qua gui su kien trung lap: %s\n",
      fireDetected ? "true (CLOSED/FIRE)" : "false (OPEN/SAFE)"
    );
    return;
  }

  // SinricPro ContactSensor expects a bool:
  // true  = contact closed (fire alert)
  // false = contact open (safe)
  bool contactClosed = fireDetected;
  const char *contactState = contactClosed ? "true (CLOSED)" : "false (OPEN)";
  const char *alarmText = fireDetected ? "FIRE" : "SAFE";

  Serial.printf(
    "[Sinric] Dang gui contact event: bool %s (%s) cho device %s\n",
    contactState,
    alarmText,
    CONTACT_ID
  );

  bool ok = fireAlertContact.sendContactEvent(contactClosed);

  Serial.printf(
    "[Sinric] sendContactEvent(%s) result: %s\n",
    contactState,
    ok ? "SUCCESS" : "FAILED"
  );

  if (ok) {
    hasReportedState = true;
    lastReportedFireState = fireDetected;
  }
}

// --- KIEM TRA TIN HIEU CHAY TU ARDUINO ---
void checkFireInput() {
  rawFireState = digitalRead(FIRE_INPUT_PIN);

  if (rawFireState != lastRawFireState) {
    lastDebounceTime = millis();
    Serial.printf(
      "[INPUT] Raw change detected: %d -> %d at %lu ms\n",
      lastRawFireState,
      rawFireState,
      millis()
    );
  }

  if ((millis() - lastDebounceTime) > DEBOUNCE_DELAY) {
    if (rawFireState != debouncedFireState) {
      debouncedFireState = rawFireState;

      Serial.printf(
        "[INPUT] Debounced state changed to: %d (%s)\n",
        debouncedFireState,
        debouncedFireState ? "FIRE" : "SAFE"
      );

      sendFireStateToSinric(debouncedFireState);
    }
  }

  lastRawFireState = rawFireState;

  if (millis() - lastPinLogTime > 5000) {
    lastPinLogTime = millis();
    Serial.printf(
      "[INPUT] Periodic state: raw=%d, debounced=%d\n",
      rawFireState,
      debouncedFireState
    );
  }
}

void setup() {
  Serial.begin(115200);
  delay(1000);
  Serial.println(F("\n===== ESP32 Fire Alert System ====="));
  Serial.println(F("[SETUP] Khoi dong..."));

  // Cau hinh chan input voi pull-down de tranh floating.
  pinMode(FIRE_INPUT_PIN, INPUT_PULLDOWN);

  rawFireState = digitalRead(FIRE_INPUT_PIN);
  lastRawFireState = rawFireState;
  debouncedFireState = rawFireState;

  Serial.printf("[SETUP] Initial pin state: %d\n", rawFireState);

  setupWiFi();

  SinricPro.onConnected([]() {
    sinricConnected = true;
    Serial.println(F("[Sinric] Da ket noi voi server"));
    printSystemState("SINRIC_CONNECTED");
    Serial.println(F("[SETUP] Khong gui trang thai ban dau. Chi gui khi input thay doi de tranh loi OPEN luc khoi dong."));
  });

  SinricPro.onDisconnected([]() {
    sinricConnected = false;
    hasReportedState = false;
    Serial.println(F("[Sinric] Mat ket noi voi server"));
    printSystemState("SINRIC_DISCONNECTED");
  });

  SinricPro.begin(APP_KEY, APP_SECRET);
  printSystemState("SETUP_DONE");
}

void loop() {
  unsigned long currentMillis = millis();

  SinricPro.handle();

  if (currentMillis - lastWifiCheck >= WIFI_CHECK_INTERVAL) {
    lastWifiCheck = currentMillis;
    checkWiFiConnection();
  }

  checkFireInput();
}

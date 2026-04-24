// Hệ thống phát hiện cháy - Arduino Uno
// Phiên bản non-blocking sử dụng millis()
#include <Servo.h>

// --- KHAI BAO CAC CHAN KET NOI ---
const int SMOKE_SENSOR_PIN = 9;    // Chan Digital 9 cho cam bien khoi
const int TEMP_SENSOR_PIN = 6;     // Chân Digital 6 cho cảm biến nhiệt độ (D0 cảm biến)
const int RED_LED_PIN = 3;         // Chân Digital 3 cho đèn LED đỏ
const int GREEN_LED_PIN = 4;       // Chân Digital 4 cho đèn LED xanh
const int BUZZER_PIN = 5;          // Chân Digital 5 cho còi báo
const int SERVO_PIN = 2;           // Chân Digital 2 cho động cơ Servo
const int PUMP_PIN = 7;            // Chân Digital 7 cho máy bơm mini
const int ESP_NOTIFY_PIN = 8;      // Chân Digital 8 - gửi tín hiệu cháy đến ESP32

// Cam bien khoi digital: HIGH = phat hien khoi
// Cam bien nhiet do digital: HIGH = phat hien nhiet do cao

// --- KHAI BÁO THỜI GIAN ---
const unsigned long SENSOR_READ_INTERVAL_MS = 200;
const unsigned long RED_LED_BLINK_INTERVAL_MS = 150;
const int ALERT_TONE_FREQUENCY = 1000;
const int SAFE_SERVO_ANGLE = 0;
const int FIRE_SERVO_ANGLE = 90;
const int SENSOR_SAMPLE_COUNT = 5;

// Tạo một đối tượng Servo để điều khiển động cơ
Servo myServo;

unsigned long lastSensorReadTime = 0;
unsigned long lastRedLedToggleTime = 0;

bool isFireDetected = false;
bool redLedState = false;
bool smokeDetected = false;
bool highTemperatureDetected = false;

void setup() {
  // Bắt đầu giao tiếp Serial để theo dõi giá trị trên máy tính
  Serial.begin(9600);
  Serial.println(F("Khoi dong he thong canh bao chay"));

  // Khai báo các chân I/O
  pinMode(SMOKE_SENSOR_PIN, INPUT);
  pinMode(TEMP_SENSOR_PIN, INPUT);
  pinMode(RED_LED_PIN, OUTPUT);
  pinMode(GREEN_LED_PIN, OUTPUT);
  pinMode(BUZZER_PIN, OUTPUT);
  pinMode(PUMP_PIN, OUTPUT);
  pinMode(ESP_NOTIFY_PIN, OUTPUT);
  digitalWrite(ESP_NOTIFY_PIN, LOW);  // Mặc định LOW = an toàn

  // Gắn động cơ Servo vào chân đã khai báo
  myServo.attach(SERVO_PIN);

  setSafeState();
}

void loop() {
  unsigned long currentMillis = millis();

  if (currentMillis - lastSensorReadTime >= SENSOR_READ_INTERVAL_MS) {
    lastSensorReadTime = currentMillis;
    readSensors();
    updateFireState();
    printSensorValues();
  }

  handleAlertIndicators(currentMillis);
}

void readSensors() {
  int smokeDetectedCount = 0;
  int highTemperatureCount = 0;

  for (int i = 0; i < SENSOR_SAMPLE_COUNT; i++) {
    if (digitalRead(SMOKE_SENSOR_PIN) == HIGH) {
      smokeDetectedCount++;
    }

    if (digitalRead(TEMP_SENSOR_PIN) == HIGH) {
      highTemperatureCount++;
    }

    delayMicroseconds(100);
  }

  smokeDetected = (smokeDetectedCount >= (SENSOR_SAMPLE_COUNT / 2 + 1));
  highTemperatureDetected = (highTemperatureCount >= (SENSOR_SAMPLE_COUNT / 2 + 1));
}

void updateFireState() {
  bool fireCondition = (smokeDetected || highTemperatureDetected);

  Serial.print(F("DEBUG: fireCondition="));
  Serial.print(fireCondition ? F("TRUE") : F("FALSE"));
  Serial.print(F(" | isFireDetected="));
  Serial.println(isFireDetected ? F("TRUE") : F("FALSE"));

  if (fireCondition && !isFireDetected) {
    isFireDetected = true;
    setFireState();
    Serial.println(F("CANH BAO: Phat hien nguy co chay"));
  } else if (!fireCondition && isFireDetected) {
    isFireDetected = false;
    setSafeState();
    Serial.println(F("Trang thai an toan da duoc khoi phuc"));
  }
}

void handleAlertIndicators(unsigned long currentMillis) {
  if (!isFireDetected) {
    return;
  }

  if (currentMillis - lastRedLedToggleTime >= RED_LED_BLINK_INTERVAL_MS) {
    lastRedLedToggleTime = currentMillis;
    redLedState = !redLedState;
    digitalWrite(RED_LED_PIN, redLedState ? HIGH : LOW);
  }
}

void printSensorValues() {
  Serial.print(F("Khoi (D9): "));
  Serial.print(smokeDetected ? F("CO") : F("KHONG"));
  Serial.print(F(" | Nhiet do cao (D0): "));
  Serial.println(highTemperatureDetected ? F("CO") : F("KHONG"));
}

void setFireState() {
  Serial.println(F("DEBUG: setFireState() called"));
  digitalWrite(GREEN_LED_PIN, LOW);   // Tắt đèn xanh
  digitalWrite(PUMP_PIN, HIGH);       // Bật máy bơm phun nước
  digitalWrite(ESP_NOTIFY_PIN, HIGH); // BÁO CHÁY cho ESP32
  Serial.print(F("DEBUG: PUMP_PIN (D7) set to HIGH, reading back: "));
  Serial.println(digitalRead(PUMP_PIN));
  Serial.println(F("DEBUG: ESP_NOTIFY_PIN (D8) set to HIGH"));
  digitalWrite(RED_LED_PIN, HIGH);    // Bật đèn đỏ ngay
  redLedState = true;
  lastRedLedToggleTime = millis();
  tone(BUZZER_PIN, ALERT_TONE_FREQUENCY);
  myServo.write(FIRE_SERVO_ANGLE);
}

void setSafeState() {
  Serial.println(F("DEBUG: setSafeState() called"));
  digitalWrite(GREEN_LED_PIN, HIGH);  // Bật đèn xanh
  digitalWrite(PUMP_PIN, LOW);        // Tắt máy bơm
  digitalWrite(ESP_NOTIFY_PIN, LOW);  // THÔNG BÁO AN TOÀN cho ESP32
  Serial.print(F("DEBUG: PUMP_PIN (D7) set to LOW, reading back: "));
  Serial.println(digitalRead(PUMP_PIN));
  Serial.println(F("DEBUG: ESP_NOTIFY_PIN (D8) set to LOW"));
  digitalWrite(RED_LED_PIN, LOW);     // Tắt đèn đỏ
  redLedState = false;
  noTone(BUZZER_PIN);
  myServo.write(SAFE_SERVO_ANGLE);
}

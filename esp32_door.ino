#define BLYNK_AUTH_TOKEN  "Bs3mN5PnU9JDireR08VBxiBX5tX_eL3N"         // Thay bằng ID của bạn
#define BLYNK_TEMPLATE_ID "TMPL65efz2UZE"
#define BLYNK_TEMPLATE_NAME "nhan"        // Thay bằng token thực tế

#include <WiFi.h>
#include <WebServer.h>
#include <LiquidCrystal_I2C.h>
#include <ESP32Servo.h>
#include <ArduinoJson.h>
#include <BlynkSimpleEsp32.h>
#include <HTTPClient.h>

char auth[] = "Bs3mN5PnU9JDireR08VBxiBX5tX_eL3N";
const char* ssid = "NNN";
const char* password = "123456789";

WebServer server(80);
LiquidCrystal_I2C lcd(0x27, 16, 2);

// Pin LED, buzzer, servo
const int LED_GREEN = 5;
const int LED_RED = 4;
const int BUZZER  = 14;
const int SERVO_PIN = 12;
// Cảm biến siêu âm
const int TRIG_PIN = 26; 
const int ECHO_PIN = 25;

Servo doorServo;

// Nút nhấn
BlynkTimer timer;

void setup() {
  Serial.begin(115200);
  WiFi.begin(ssid, password);
  Blynk.begin(auth, ssid, password);
  lcd.init(); 
  lcd.backlight();

  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);
  pinMode(LED_GREEN, OUTPUT);
  pinMode(LED_RED, OUTPUT);
  pinMode(BUZZER, OUTPUT);

  doorServo.attach(SERVO_PIN);
  doorServo.write(0);  // Cửa mặc định đóng

  lcd.setCursor(0,0);
  lcd.print("Dang ket noi...");
  while (WiFi.status() != WL_CONNECTED) {
    delay(500); Serial.print(".");
  }
  lcd.clear();
  lcd.print("WiFi: OK");
  lcd.setCursor(0,1);
  lcd.print(WiFi.localIP());

  server.on("/fail", HTTP_POST, handleFail);
  server.on("/distance", HTTP_GET, handleDistance);
  server.on("/open", HTTP_POST, handleOpen);
  server.begin();
}
float getDistance() {
  digitalWrite(TRIG_PIN, LOW);
  delayMicroseconds(2);
  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG_PIN, LOW);

  long duration = pulseIn(ECHO_PIN, HIGH);
  float distanceCm = duration * 0.034 / 2;
  return distanceCm;
}
void handleDistance() {
  float distance = getDistance();
  StaticJsonDocument<100> doc;
  doc["distance"] = distance;
  String json;
  serializeJson(doc, json);
  server.send(200, "application/json", json);
}
void sendDistanceToFlask() {
  float distance = getDistance();
  if (distance > 0 && distance < 40) { // Ví dụ: < 40cm thì báo
    // Gửi HTTP POST đến Flask: /distance
    // (Dùng HTTPClient)
  }
}

void handleOpen() {
  String body = server.arg("plain");
  StaticJsonDocument<200> doc;
  DeserializationError err = deserializeJson(doc, body);

  String name = "Khach";
  if (!err && doc.containsKey("name")) {
    name = doc["name"].as<String>();
    Serial.print("Welcome: "); Serial.println(name);

    if (name == "unknown") {
      showMismatch();  // THÊM hàm xử lý không khớp
    } else {
      showSuccess(name);
    }
  } else {
    Serial.println("No valid name");
    showFailure();  // Không có name thì cũng báo lỗi
  }

  server.send(200, "text/plain", "OK");
}


void showSuccess(String name) {
  lcd.clear();
  lcd.setCursor(0,0);
  lcd.print("Xin chao:");
  lcd.setCursor(0,1);
  lcd.print(name);
  Blynk.virtualWrite(V7, name);

  digitalWrite(LED_GREEN, HIGH);
  digitalWrite(LED_RED, LOW);
  tone(BUZZER, 1000, 200);

  doorServo.write(90);
  delay(3000);
  doorServo.write(0);

  delay(1000);
  digitalWrite(LED_GREEN, LOW);
  lcd.clear();
}

void showFailure() {
  lcd.clear();
  lcd.setCursor(0,0);
  lcd.print("KHONG XAC DINH");

  digitalWrite(LED_RED, HIGH);
  tone(BUZZER, 500, 500);
  delay(1000);
  noTone(BUZZER);
  digitalWrite(LED_RED, LOW);
  Blynk.virtualWrite(V7, "Unknown");
  lcd.clear();
}
void showMismatch() {
  lcd.clear();
  lcd.setCursor(0,0);
  lcd.print("KHUON MAT SAI!");
  
  digitalWrite(LED_RED, HIGH);
  tone(BUZZER, 300, 500);
  delay(1000);
  noTone(BUZZER);
  digitalWrite(LED_RED, LOW);
  
  Blynk.virtualWrite(V7, "Khong khop");
  lcd.clear();
}

 BLYNK_WRITE(V8) {
  int doorCmd = param.asInt();
  if (doorCmd == 1) {
    Serial.println("App mo cua tu xa");
    showSuccess("App");
    Blynk.virtualWrite(V8, 0); // Reset lại switch
  }
}

bool faceRecognitionActive = false; // Trạng thái nhận diện

unsigned long lastTriggerTime = 0;
const unsigned long triggerCooldown = 20000; // 1 giây chống spam

void loop() {
  Blynk.run();
  server.handleClient();

  float distance = getDistance();
  unsigned long now = millis();

  // Khi lại gần (< 40 cm) và chưa bật
  if (distance > 0 && distance < 40 && !faceRecognitionActive && now - lastTriggerTime > triggerCooldown) {
    faceRecognitionActive = true;
    lastTriggerTime = now;
    Serial.println("📷 Có người gần - BẬT nhận diện");

    HTTPClient http;
    http.begin("http://192.168.126.93:5000/start");
    http.GET();
    http.end();
  }

  // Khi ra xa (>= 40 cm) và đang bật
  else if (distance >= 40 && faceRecognitionActive && now - lastTriggerTime > triggerCooldown) {
    faceRecognitionActive = false;
    lastTriggerTime = now;
    Serial.println("🚪 Người đi xa - TẮT nhận diện");

    HTTPClient http;
    http.begin("http://192.168.126.93:5000/stop");
    http.GET();
    http.end();

     lcd.clear();
  }
}


void handleFail() {
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("KHUON MAT SAI!");
  digitalWrite(LED_RED, HIGH);   // Bật LED đỏ
  digitalWrite(LED_GREEN, LOW);  // Tắt LED xanh
  tone(BUZZER, 1000, 500);       // Kêu còi 0.5s
  server.send(200, "text/plain", "Fail OK");
}





#include "esp_camera.h"
#include <WiFi.h>
#include <HTTPClient.h>

// ====== Cấu hình cho module AI Thinker ======
#define CAMERA_MODEL_AI_THINKER
#include "camera_pins.h"

// ====== Thông tin WiFi ======
const char* ssid = "Pigga";
const char* password = "September23";

// ⚠️ Thay bằng IP thật của máy tính chạy Flask (xem IP bằng lệnh ipconfig hoặc ifconfig)
String serverUrl = "http://10.133.249.93:5000/upload";

// ====== Thiết lập camera ======
void startCamera() {
  camera_config_t config;
  config.ledc_channel = LEDC_CHANNEL_0;
  config.ledc_timer   = LEDC_TIMER_0;
  config.pin_d0       = Y2_GPIO_NUM;
  config.pin_d1       = Y3_GPIO_NUM;
  config.pin_d2       = Y4_GPIO_NUM;
  config.pin_d3       = Y5_GPIO_NUM;
  config.pin_d4       = Y6_GPIO_NUM;
  config.pin_d5       = Y7_GPIO_NUM;
  config.pin_d6       = Y8_GPIO_NUM;
  config.pin_d7       = Y9_GPIO_NUM;
  config.pin_xclk     = XCLK_GPIO_NUM;
  config.pin_pclk     = PCLK_GPIO_NUM;
  config.pin_vsync    = VSYNC_GPIO_NUM;
  config.pin_href     = HREF_GPIO_NUM;
  config.pin_sccb_sda = SIOD_GPIO_NUM;
  config.pin_sccb_scl = SIOC_GPIO_NUM;
  config.pin_pwdn     = PWDN_GPIO_NUM;
  config.pin_reset    = RESET_GPIO_NUM;
  config.xclk_freq_hz = 20000000;
  config.pixel_format = PIXFORMAT_JPEG;

  // Độ phân giải và chất lượng ảnh
  config.frame_size   = FRAMESIZE_VGA;   // VGA = 640x480
  config.jpeg_quality = 12;              // 0-63 (chất lượng cao -> thấp)
  config.fb_count     = 1;

  // Khởi tạo camera
  esp_err_t err = esp_camera_init(&config);
  if (err != ESP_OK) {
    Serial.printf("❌ Camera init failed! Lỗi 0x%x\n", err);
    ESP.restart();
  } else {
    Serial.println("✅ Camera khởi tạo thành công!");
  }
}

void setup() {
  Serial.begin(115200);
  Serial.setDebugOutput(false);
  Serial.println("\n==========================");
  Serial.println("📷 ESP32-CAM gửi ảnh về server Flask");
  Serial.println("==========================");

  // Kết nối WiFi
  WiFi.begin(ssid, password);
  Serial.print("🔌 Đang kết nối WiFi");
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\n✅ WiFi đã kết nối!");
  Serial.print("🌐 IP ESP32-CAM: ");
  Serial.println(WiFi.localIP());

  // Khởi động camera
  startCamera();
}

void loop() {
  if (WiFi.status() == WL_CONNECTED) {
    Serial.println("📸 Đang chụp ảnh...");

    camera_fb_t *fb = esp_camera_fb_get();
    if (!fb) {
      Serial.println("❌ Lỗi chụp ảnh!");
      delay(2000);
      return;
    }

    Serial.printf("✅ Ảnh chụp thành công! Kích thước: %d bytes\n", fb->len);

    // Gửi ảnh đến server Flask
    HTTPClient http;
    http.begin(serverUrl);
    http.addHeader("Content-Type", "application/octet-stream");

    Serial.println("📤 Đang gửi ảnh lên server...");
    int httpResponseCode = http.POST(fb->buf, fb->len);

    if (httpResponseCode > 0) {
      String response = http.getString();
      Serial.printf("✅ Ảnh đã gửi! Server trả về (%d): %s\n", httpResponseCode, response.c_str());
    } else {
      Serial.printf("❌ Lỗi gửi ảnh: %d\n", httpResponseCode);
    }

    http.end();
    esp_camera_fb_return(fb);
  } else {
    Serial.println("⚠️ Mất kết nối WiFi! Đang thử lại...");
    WiFi.reconnect();
  }

  delay(5000); // Gửi ảnh mỗi 5 giây
}

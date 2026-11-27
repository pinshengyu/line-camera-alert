#include "esp_camera.h"
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <UrlEncode.h>

#define CAMERA_MODEL_AI_THINKER
#include "camera_pins.h"
#include "secrets.h"  // Wi-Fi、Worker 網址、API key 等設定，請由 secrets.example.h 複製

#define RED_LED   15
#define GREEN_LED 12

const char* CLOUDINARY_HOST = "api.cloudinary.com";
const int   CLOUDINARY_PORT = 443;

unsigned long lastCapture = 0;
const unsigned long CAPTURE_INTERVAL_MS = 30000;

void setupCamera() {
  camera_config_t config;
  config.ledc_channel = LEDC_CHANNEL_0;
  config.ledc_timer   = LEDC_TIMER_0;
  config.pin_d0 = Y2_GPIO_NUM;
  config.pin_d1 = Y3_GPIO_NUM;
  config.pin_d2 = Y4_GPIO_NUM;
  config.pin_d3 = Y5_GPIO_NUM;
  config.pin_d4 = Y6_GPIO_NUM;
  config.pin_d5 = Y7_GPIO_NUM;
  config.pin_d6 = Y8_GPIO_NUM;
  config.pin_d7 = Y9_GPIO_NUM;
  config.pin_xclk = XCLK_GPIO_NUM;
  config.pin_pclk = PCLK_GPIO_NUM;
  config.pin_vsync = VSYNC_GPIO_NUM;
  config.pin_href = HREF_GPIO_NUM;
  config.pin_sccb_sda = SIOD_GPIO_NUM;
  config.pin_sccb_scl = SIOC_GPIO_NUM;
  config.pin_pwdn = PWDN_GPIO_NUM;
  config.pin_reset = RESET_GPIO_NUM;
  config.xclk_freq_hz = 20000000;
  config.pixel_format = PIXFORMAT_JPEG;
  config.frame_size = FRAMESIZE_QVGA;
  config.jpeg_quality = 12;
  config.fb_count = 1;

  esp_camera_init(&config);
}

String httpsGET(const String& url, int& code) {
  WiFiClientSecure client;
  client.setInsecure();

  String u = url.substring(8);
  int s = u.indexOf('/');
  String host = u.substring(0, s);
  String path = u.substring(s);

  client.connect(host.c_str(), 443);
  client.print("GET " + path + " HTTP/1.1\r\n");
  client.print("Host: " + host + "\r\n");
  client.print("x-api-key: " + String(DEVICE_API_KEY) + "\r\n");
  client.print("Connection: close\r\n\r\n");

  String status = client.readStringUntil('\n');
  code = status.substring(9,12).toInt();

  while (client.readStringUntil('\n') != "\r") {}
  String body = client.readString();
  return body;
}

String uploadCloudinary(camera_fb_t* fb) {
  WiFiClientSecure client;
  client.setInsecure();
  client.connect(CLOUDINARY_HOST, CLOUDINARY_PORT);

  String boundary = "----ESP32";
  String head =
    "--" + boundary + "\r\n"
    "Content-Disposition: form-data; name=\"upload_preset\"\r\n\r\n" +
    CLOUDINARY_UPLOAD_PRESET + "\r\n"
    "--" + boundary + "\r\n"
    "Content-Disposition: form-data; name=\"file\"; filename=\"cam.jpg\"\r\n"
    "Content-Type: image/jpeg\r\n\r\n";
  String tail = "\r\n--" + boundary + "--\r\n";

  uint32_t len = head.length() + fb->len + tail.length();

  client.print("POST " + String(CLOUDINARY_UPLOAD_PATH) + " HTTP/1.1\r\n");
  client.print("Host: " + String(CLOUDINARY_HOST) + "\r\n");
  client.print("Content-Type: multipart/form-data; boundary=" + boundary + "\r\n");
  client.print("Content-Length: " + String(len) + "\r\n\r\n");
  client.print(head);
  client.write(fb->buf, fb->len);
  client.print(tail);

  client.readStringUntil('\n');
  while (client.readStringUntil('\n') != "\r") {}
  String body = client.readString();

  int k = body.indexOf("\"secure_url\":\"");
  if (k < 0) return "";
  int s = k + 14;
  int e = body.indexOf('"', s);
  String url = body.substring(s, e);
  url.replace("\\/", "/");
  return url;
}

void setLED(const String& status) {
  if (status == "safe") {
    digitalWrite(GREEN_LED, HIGH);
    digitalWrite(RED_LED, LOW);
  } 
  else if (status == "danger") {
    digitalWrite(RED_LED, HIGH);
    digitalWrite(GREEN_LED, LOW);
  } 
  else {
    // pending / unknown：全滅
    digitalWrite(RED_LED, LOW);
    digitalWrite(GREEN_LED, LOW);
  }
}
void setup() {
  Serial.begin(115200);
  pinMode(RED_LED, OUTPUT);
  pinMode(GREEN_LED, OUTPUT);

  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) delay(300);

  setupCamera();
  lastCapture = 0;
}

void loop() {
  if (millis() - lastCapture > CAPTURE_INTERVAL_MS) {
    lastCapture = millis();
    camera_fb_t* fb = esp_camera_fb_get();
    if (fb) {
      String img = uploadCloudinary(fb);
      esp_camera_fb_return(fb);
      if (img.length()) {
        int c;
        httpsGET(String(WORKER_BASE) + "/notify?image_url=" + urlEncode(img), c);
      }
    }
  }

  int code;
  String status = httpsGET(String(WORKER_BASE) + "/status", code);
  status.trim();
  setLED(status);

  delay(3000);
}

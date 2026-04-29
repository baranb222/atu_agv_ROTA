#include "esp_camera.h"

//  kamera pinlerinin numaralsri(pin nolar rastgele)
#define PWDN_GPIO_NUM     32
#define RESET_GPIO_NUM    -1
#define XCLK_GPIO_NUM      0
#define SIOD_GPIO_NUM     26
#define SIOC_GPIO_NUM     27
#define Y9_GPIO_NUM       35
#define Y8_GPIO_NUM       34
#define Y7_GPIO_NUM       39
#define Y6_GPIO_NUM       36
#define Y5_GPIO_NUM       21
#define Y4_GPIO_NUM       19
#define Y3_GPIO_NUM       18
#define Y2_GPIO_NUM        5
#define VSYNC_GPIO_NUM    25
#define HREF_GPIO_NUM     23
#define PCLK_GPIO_NUM     22

// renk tespit durumu 
enum ColorDetector { NONE, RED, GREEN };
ColorDetector colorResult = NONE;

// rgbyi hsvye cevirme fonksiyonu
void rgbToHsv(float r, float g, float b, float &h, float &s, float &v) {
  float minRGB = min(r, min(g, b));
  float maxRGB = max(r, max(g, b));
  float delta = maxRGB - minRGB;

  v = maxRGB;

  if (delta == 0) {  
    h = 0;
    s = 0;
    return;
  }

  if (maxRGB != 0) s = delta / maxRGB;
  else {
    s = 0;
    h = 0;
    return;
  }

  if (r == maxRGB) h = (g - b) / delta;
  else if (g == maxRGB) h = 2 + (b - r) / delta;
  else h = 4 + (r - g) / delta;

  h *= 60;
  if (h < 0) h += 360;
}

// diger seyleri cin1
void sensorArea() {
  // sensor kodlari
}

// arac kontrolu
void vehicleMovement() {
  // motor kontrolu
}

void setup() {
  Serial.begin(115200);

  camera_config_t config;
  config.ledc_channel = LEDC_CHANNEL_0;
  config.ledc_timer = LEDC_TIMER_0;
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
  config.pin_sscb_sda = SIOD_GPIO_NUM;
  config.pin_sscb_scl = SIOC_GPIO_NUM; 
  config.pin_pwdn = PWDN_GPIO_NUM;
  config.pin_reset = RESET_GPIO_NUM;
  config.xclk_freq_hz = 20000000;
  config.pixel_format = PIXFORMAT_RGB565;
  config.frame_size = FRAMESIZE_QVGA;
  config.fb_count = 1;

  esp_err_t err = esp_camera_init(&config);
  if (err != ESP_OK) {
    Serial.printf("camera not online: 0x%x", err);
    return;
  }
  Serial.println("camera system ready!");
}

void loop() {
  camera_fb_t * fb = esp_camera_fb_get();
  if (!fb) return;

  int r_count = 0, g_count = 0;

  // renk ornekleme 
  for (int i = 0; i < (fb->width * fb->height); i += 10) {

    uint16_t pixel = ((uint16_t*)fb->buf)[i];

    //  RGB donysumu
    float r = ((pixel >> 11) & 0x1F) / 31.0 * 255;
    float g = ((pixel >> 5) & 0x3F) / 63.0 * 255;
    float b = (pixel & 0x1F) / 31.0 * 255;

    float h, s, v;
    rgbToHsv(r, g, b, h, s, v);

    if (((h <= 15) || (h >= 345)) && s > 0.4 && v > 40) r_count++;
    else if ((h >= 90 && h <= 150) && s > 0.4 && v > 40) g_count++;
  }

  // dinamik esik
  int threshold = (fb->width * fb->height) / 200;

  if (r_count > threshold) colorResult = RED;
  else if (g_count > threshold) colorResult = GREEN;
  else colorResult = NONE;

  esp_camera_fb_return(fb);

  sensorArea();
  vehicleMovement();

  if (colorResult == RED) Serial.println("RED");
  else if (colorResult == GREEN) Serial.println("GREEN");

  delay(30);
}
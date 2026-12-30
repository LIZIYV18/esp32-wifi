#include <WiFi.h>
#include <Adafruit_NeoPixel.h>

const char* STA_SSID = "seewo-8A6FC5";
const char* STA_PASS = "12345678";

const char* AP_SSID = "ESP32-S3-Repeater";
const char* AP_PASS = "12345678";

IPAddress AP_IP(192, 168, 50, 1);
IPAddress AP_GW(192, 168, 50, 1);
IPAddress AP_MASK(255, 255, 255, 0);

#define RGB_LED_PIN 48
Adafruit_NeoPixel rgb(1, RGB_LED_PIN, NEO_GRB + NEO_KHZ800);

enum State { BOOT, CONNECTING, RUNNING, ERROR };
State state = BOOT;

void setRGB(int r, int g, int b) {
  rgb.setPixelColor(0, rgb.Color(r, g, b));
  rgb.show();
}

void updateLED() {
  static unsigned long last = 0;
  static bool on = false;
  unsigned long now = millis();

  if (state == BOOT) {
    if (now - last > 500) {
      last = now;
      on = !on;
      setRGB(0, 0, on ? 50 : 0);
    }
  } else if (state == CONNECTING) {
    if (now - last > 120) {
      last = now;
      on = !on;
      setRGB(on ? 60 : 0, on ? 50 : 0, 0);
    }
  } else if (state == RUNNING) {
    int phase = now % 3000;
    int b = (phase < 1500) ? map(phase, 0, 1500, 0, 60)
                           : map(phase, 1500, 3000, 60, 0);
    setRGB(0, b, 0);
  } else {
    if (now - last > 60) {
      last = now;
      on = !on;
      setRGB(on ? 80 : 0, 0, 0);
    }
  }
}

void setup() {
  Serial.begin(115200);
  delay(300);

  rgb.begin();
  rgb.setBrightness(80);
  rgb.clear();
  rgb.show();

  WiFi.persistent(false);
  WiFi.mode(WIFI_AP_STA);

  WiFi.softAPConfig(AP_IP, AP_GW, AP_MASK);
  WiFi.softAP(AP_SSID, AP_PASS);

  state = CONNECTING;
  WiFi.begin(STA_SSID, STA_PASS);
}

void loop() {
  updateLED();

  static unsigned long lastTry = 0;

  if (WiFi.status() == WL_CONNECTED) {
    if (state != RUNNING) {
      WiFi.AP.enableNAPT(true);
      state = RUNNING;
    }
  } else {
    state = CONNECTING;
    if (millis() - lastTry > 5000) {
      lastTry = millis();
      WiFi.reconnect();
    }
  }
}

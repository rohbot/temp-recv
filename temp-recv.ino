#include <WiFi.h>
#include <esp_now.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

// -------- I2C OLED config --------
#define OLED_WIDTH   128
#define OLED_HEIGHT  64
#define OLED_RESET   -1
#define OLED_ADDR    0x3C          // change to 0x3D if needed
#define SDA_PIN      5             // change if your wiring differs
#define SCL_PIN      6

Adafruit_SSD1306 display(OLED_WIDTH, OLED_HEIGHT, &Wire, OLED_RESET);

// -------- ESPNOW config ----------
static const uint8_t ESPNOW_CHANNEL = 1;

// Packet: temperature only (must match sender)
typedef struct {
  float temperatureC;
} SensorPacket;

// State
float lastTemp = NAN;
unsigned long lastRxMillis = 0;

// UI update cadence
unsigned long lastUiTick = 0;
const unsigned long UI_TICK_MS = 1000; // refresh "secs since last pkt" every second

// Renders the whole screen
void renderScreen() {
  display.clearDisplay();

  // Header
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(0, 0);
  display.println(F("ESP-NOW Temp (C)"));

  // Temperature (big)
  display.setTextSize(3);
  display.setCursor(0, 18);
  if (isnan(lastTemp)) {
    display.println(F("--.-"));
  } else {
    char buf[16];
    dtostrf(lastTemp, 0, 1, buf); // one decimal
    display.print(buf);
  }

  // Seconds since last packet (bottom-right)
  display.setTextSize(1);
  char sinceBuf[20];
  if (lastRxMillis == 0) {
    snprintf(sinceBuf, sizeof(sinceBuf), "Since: -- s");
  } else {
    unsigned long secs = (millis() - lastRxMillis) / 1000UL;
    snprintf(sinceBuf, sizeof(sinceBuf), "Since: %lus", secs);
  }
  // right-align it
  int16_t x1, y1;
  uint16_t w, h;
  display.getTextBounds(sinceBuf, 0, 0, &x1, &y1, &w, &h);
  display.setCursor(OLED_WIDTH - w - 2, OLED_HEIGHT - h - 2);
  display.print(sinceBuf);

  display.display();
}

// New API signature for Arduino-ESP32 v3.x (IDF 5.x)
void onEspNowRecv(const esp_now_recv_info_t* info, const uint8_t* incomingData, int len) {
  if (len != sizeof(SensorPacket) || incomingData == nullptr) return;

  SensorPacket pkt;
  memcpy(&pkt, incomingData, sizeof(pkt));

  lastTemp = pkt.temperatureC;
  lastRxMillis = millis();

  // Update immediately on packet
  renderScreen();
}

void setup() {
  Serial.begin(115200);
  delay(300);
  Serial.println(F("ESP32 Receiver: OLED + ESP-NOW (temp, secs since last pkt)"));

  // I2C / OLED
  Wire.begin(SDA_PIN, SCL_PIN);
  if (!display.begin(SSD1306_SWITCHCAPVCC, OLED_ADDR)) {
    Serial.println(F("SSD1306 init failed. Check wiring/address."));
  } else {
    display.clearDisplay();
    display.setTextSize(1);
    display.setTextColor(SSD1306_WHITE);
    display.setCursor(0, 0);
    display.println(F("Waiting for temp..."));
    display.display();
  }

  // WiFi station + fixed channel
  WiFi.mode(WIFI_STA);
  WiFi.disconnect(true, true);
  delay(100);
  WiFi.setChannel(ESPNOW_CHANNEL, WIFI_SECOND_CHAN_NONE);

  Serial.print(F("My MAC: "));
  Serial.println(WiFi.macAddress());
  Serial.print(F("Listening on channel "));
  Serial.println(ESPNOW_CHANNEL);

  // ESP-NOW
  if (esp_now_init() != ESP_OK) {
    Serial.println(F("ESP-NOW init failed!"));
    return;
  }
  esp_now_register_recv_cb(onEspNowRecv);

  // First render
  renderScreen();
  lastUiTick = millis();
}

void loop() {
  // Periodically refresh the "seconds since last packet" line
  if (millis() - lastUiTick >= UI_TICK_MS) {
    lastUiTick = millis();
    renderScreen();
  }

  // nothing else; packets handled in callback
}

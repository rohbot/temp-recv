#include <WiFi.h>
#include <esp_now.h>

static const uint8_t ESPNOW_CHANNEL = 1;

typedef struct {
  float temperatureC;
} SensorPacket;

void onEspNowRecv(const esp_now_recv_info_t* info, const uint8_t* incomingData, int len) {
  if (len != sizeof(SensorPacket)) {
    Serial.println("Unexpected packet size");
    return;
  }
  SensorPacket pkt;
  memcpy(&pkt, incomingData, sizeof(pkt));

  char macStr[18];
  const uint8_t* mac = info->src_addr;
  snprintf(macStr, sizeof(macStr), "%02X:%02X:%02X:%02X:%02X:%02X",
           mac[0], mac[1], mac[2], mac[3], mac[4], mac[5]);

  Serial.print("From "); Serial.print(macStr);
  Serial.print(" | Temp: "); Serial.print(pkt.temperatureC); Serial.println(" °C");
}

void setup() {
  Serial.begin(115200);
  delay(300);
  Serial.println("ESP32 Receiver: broadcast temperature");

  WiFi.mode(WIFI_STA);
  WiFi.disconnect(true, true);
  delay(100);
  WiFi.setChannel(ESPNOW_CHANNEL, WIFI_SECOND_CHAN_NONE);

  Serial.print("My MAC: ");
  Serial.println(WiFi.macAddress());

  if (esp_now_init() != ESP_OK) {
    Serial.println("ESP-NOW init failed!");
    return;
  }
  esp_now_register_recv_cb(onEspNowRecv);

  Serial.print("Listening on channel ");
  Serial.println(ESPNOW_CHANNEL);
}

void loop() {
  // handled in callback
}

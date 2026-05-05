#include <WiFi.h>
#include <esp_now.h>
#include <ESP32Servo.h>


Servo servo;
int flexValue = 0;

const int UNBEND_LOW  = 801;
const int UNBEND_HIGH = 1200;
const int BEND_LOW    = 500;
const int BEND_HIGH   = 800;

void onReceive(const uint8_t *mac, const uint8_t *data, int len) {
  if (len == sizeof(flexValue)) {
    memcpy(&flexValue, data, sizeof(flexValue));
  }
}

void setup() {
  Serial.begin(115200);
  WiFi.mode(WIFI_STA);
  WiFi.disconnect();
  if (esp_now_init() != ESP_OK) {
    Serial.println("ESP-NOW init failed!");
    return;
  }
  esp_now_register_recv_cb(onReceive);
  servo.attach(4);   
  servo.write(90);   //init posistion
  Serial.println("Nano receiver + servo ready");
}

void loop() {
  Serial.println(flexValue);
  if (flexValue >= UNBEND_LOW && flexValue <= UNBEND_HIGH) {
    servo.write(0);   // fully unbent
  } 
  else if (flexValue >= BEND_LOW && flexValue <= BEND_HIGH) {
    servo.write(180); // fully bent
  }

  delay(100);
}

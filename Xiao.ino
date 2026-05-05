#include <WiFi.h>
#include <esp_now.h>
#include <Adafruit_MPU6050.h>
#include <Adafruit_Sensor.h>
#include <Wire.h>

uint8_t macNano32[]    = {0x48, 0xCA, 0x43, 0x2F, 0x80, 0x94};   // servo
uint8_t macBrushless[] = {0xF4, 0x65, 0x0B, 0x54, 0xA7, 0xF8};  // brushless motors
const int flexPin = A0;
Adafruit_MPU6050 mpu;

typedef struct {
  int flex;
} FlexPacket;

typedef struct {
  float accX, accY, accZ;
  float gyroX, gyroY, gyroZ;
} IMUPacket;

FlexPacket flexData;
IMUPacket imuData;

void setup() {
  Serial.begin(115200);
  delay(1000);
  Serial.println("\n=== XIAO ESP32-S3 MASTER ===");

  Wire.begin();  
  if (!mpu.begin(0x68)) {
    Serial.println("MPU6050 not found");
  } else {
    Serial.println("MPU6050 connected");
    mpu.setAccelerometerRange(MPU6050_RANGE_8_G);
    mpu.setGyroRange(MPU6050_RANGE_500_DEG);
    mpu.setFilterBandwidth(MPU6050_BAND_21_HZ);
  }

  WiFi.mode(WIFI_STA);
  WiFi.disconnect();
  if (esp_now_init() != ESP_OK) {
    Serial.println("ESP-NOW init failed!");
    while (1);
  }

  esp_now_peer_info_t peerNano{};
  memcpy(peerNano.peer_addr, macNano32, 6);
  peerNano.channel = 0;
  peerNano.encrypt = false;
  esp_now_add_peer(&peerNano);

  esp_now_peer_info_t peerBrush{};
  memcpy(peerBrush.peer_addr, macBrushless, 6);
  peerBrush.channel = 0;
  peerBrush.encrypt = false;
  esp_now_add_peer(&peerBrush);

  Serial.println("ESP-NOW ready\n");
}

void loop() {
  flexData.flex = analogRead(flexPin);
  esp_now_send(macNano32, (uint8_t *)&flexData, sizeof(flexData));
  Serial.printf("Flex: %d\n", flexData.flex);

  sensors_event_t a, g, t;
  mpu.getEvent(&a, &g, &t);
  imuData.accX = a.acceleration.x;
  imuData.accY = a.acceleration.y;
  imuData.accZ = a.acceleration.z;
  imuData.gyroX = g.gyro.x;
  imuData.gyroY = g.gyro.y;
  imuData.gyroZ = g.gyro.z;

  esp_now_send(macBrushless, (uint8_t *)&imuData, sizeof(imuData));
  Serial.printf("Sent IMU  accX: %.2f accY: %.2f accZ: %.2f  gyroY: %.2f\n\n", imuData.accX,imuData.accY,imuData.accZ, imuData.gyroY);

  delay(200);  
}



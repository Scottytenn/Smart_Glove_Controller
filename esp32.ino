#include <Arduino.h>
#include <WiFi.h>
#include <esp_now.h>
#include <math.h>

const int MOTOR_LEFT  = 25;
const int MOTOR_RIGHT = 26;
const int FREQ = 20000;
const int RES  = 8;
typedef struct {
  float accX, accY, accZ;
  float gyroX, gyroY, gyroZ;
} IMUPacket;

volatile IMUPacket imu;
volatile unsigned long lastRxMs = 0;

const float PITCH_MIN = -30.0;
const float PITCH_MAX =  30.0;
const float ROLL_MIN  = -30.0;
const float ROLL_MAX  =  30.0;
const int FWD_MAX  = 255;
const int TURN_MAX = 200;

void onReceive(const esp_now_recv_info *info, const uint8_t *data, int len) {
  if (len == sizeof(IMUPacket)) {
    memcpy((void*)&imu, data, sizeof(IMUPacket));
    lastRxMs = millis();
  }
}

void driveMotor(int pin, int cmd) {
  int pwm = abs(cmd);
  ledcWrite(pin, pwm);
}

void updateDrive() {
  IMUPacket m;
  memcpy(&m, (const void*)&imu, sizeof(IMUPacket));
  float pitch = atan2f(-m.accX, sqrtf(m.accY*m.accY + m.accZ*m.accZ)) * 180.0f / M_PI;
  float roll  = atan2f(m.accY, m.accZ) * 180.0f / M_PI;
  int fwd  = map(pitch, PITCH_MIN, PITCH_MAX,  FWD_MAX, -FWD_MAX);
  int turn = map(roll,  ROLL_MIN,  ROLL_MAX,   TURN_MAX, -TURN_MAX);
  int leftCmd  = constrain(fwd - turn,  -255, 255);
  int rightCmd = constrain(fwd + turn, -255, 255);

  driveMotor(MOTOR_LEFT,  leftCmd);
  driveMotor(MOTOR_RIGHT, rightCmd);
  Serial.printf("Pitch:%6.1f  Roll:%6.1f | L:%4d  R:%4d\n", pitch, roll, leftCmd, rightCmd);
}

void setup() {
  Serial.begin(115200);
  WiFi.mode(WIFI_STA);
  WiFi.disconnect(true, true);

  if (esp_now_init() != ESP_OK) {
    Serial.println("ESP-NOW init failed!");
    while (1) delay(100);
  }
  esp_now_register_recv_cb(onReceive);
  ledcAttach(MOTOR_LEFT,  FREQ, RES);
  ledcAttach(MOTOR_RIGHT, FREQ, RES);
}
void loop() {
  updateDrive();
  delay(20);
}

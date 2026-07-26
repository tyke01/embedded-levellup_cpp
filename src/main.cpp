#include <Arduino.h>

struct RingBuffer {
  uint8_t data[8];
  uint8_t head;
  uint8_t tail;

  // Constructor
  RingBuffer() {
    head = 0;
    tail = 0;
  }
};

struct RobotSoftware {
  int speed;
  float temp;
  bool enabled;

  RobotSoftware() {
    speed = 0;
    temp = 0.0;
    enabled = false;
  };
};

RingBuffer rxBuf;
RobotSoftware robot;

void setup() {
  Serial.begin(115200);
  Serial.printf("head = %d\n", rxBuf.head);
  Serial.printf("tail = %d\n", rxBuf.tail);

  Serial.printf("speed = %d\n", robot.speed);
  Serial.printf("temp = %f\n", robot.temp);
  Serial.printf("enabled = %s\n", robot.enabled ? "true" : "false");
}

void loop() {}
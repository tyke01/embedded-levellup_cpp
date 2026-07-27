#include <Arduino.h>

struct Motor {
  int speed;
  int pin;
  String name;

  Motor(int gpio, String motorName) : speed(0), pin(gpio), name(motorName) {};
  Motor() : speed(0), pin(-1), name("motor name") {};
};

// we us const to make sure printMotor cannot be motified. modifying this
// function directly changes motor
void printMotor(const Motor &motor) {
  // motor.speed = 999;
  Serial.printf("%d\n", motor.pin);
}

void setup() { Serial.begin(115200); }

void loop() {}
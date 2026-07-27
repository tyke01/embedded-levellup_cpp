#include <Arduino.h>

struct Motor {
  int speed;
  int pin;
  String name;

  // Motor(int gpio, String motorName) {
  //   speed = 0;
  //   pin = gpio;
  //   name = motorName;
  // }
  // 👆🏻This can also be done like this👇🏻
  Motor(int gpio, String motorName) : speed(0), pin(gpio), name(motorName) {}

  Motor() {
    speed = 0;
    pin = -1;
    name = "Test Motor";
  }
};

Motor LeftMotor(5, "Left Motor");
Motor RightMotor(6, "Right Motor");
Motor TestMotor;

void printMotor(Motor motor) {
  Serial.printf("Motor Pin: %p\n", &motor);
  motor.speed = 999;
}

void printMotor2(Motor& motor2){
  Serial.printf("Motor Pin: %p\n", &motor2);
  motor2.speed = 999;
}

void setup() {
  Serial.begin(115200);
  Serial.printf("Left Motor Pin: %d\n", LeftMotor.pin);
  Serial.printf("Right Motor Pin: %d\n", RightMotor.pin);

  Serial.printf("Left motor speed: %d\n", LeftMotor.speed);
  printMotor(LeftMotor);
  printMotor2(RightMotor);
  Serial.printf("Right motor Original: %p\n", &RightMotor);


}

void loop() {}
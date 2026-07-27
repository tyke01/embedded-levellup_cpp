#include <Arduino.h>

struct Motor {
  int speed;
  int pin;
  String name;

public:
  Motor(int gpio, String motorName) : speed(0), pin(gpio), name(motorName) {};
};

class MotorClass {
private:
  int speed;

public:
  void setSpeed(int newSpeed) {
    if (newSpeed < 0) {
      newSpeed = 0;
    } else if (newSpeed > 255) {
      newSpeed = 255;
    }

    speed = newSpeed;
  };

  int getSpeed() {
    return speed;
  }
};

Motor leftMotor(18, "left motor");
MotorClass newMotor;

void setup() {
  Serial.begin(115200);
  leftMotor.speed = 100;

  newMotor.setSpeed(100);
  Serial.printf("motor speed is %d\n", newMotor.getSpeed());
}

void loop() {}
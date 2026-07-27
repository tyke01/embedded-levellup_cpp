#pragma once

class Motor {
private:
  int speed;
  int pin;

public:
  Motor(int gpio) : pin(gpio), speed(0) {};
  void setSpeed(int newSpeed);
  int getSpeed();
  void stop();
};
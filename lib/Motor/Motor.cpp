#include "Motor.h"

void Motor::setSpeed(int value) { speed = value; }

int Motor::getSpeed() { return speed; }

void Motor::stop() { speed = 0; }
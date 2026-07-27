#include <Arduino.h>
#include <Motor.h>
#include <Drone.h>

Drone tricopter;
Motor motor(12);

void setup() {
  Serial.begin(115200);
  motor.setSpeed(200);
  float voltage = tricopter.getVoltage();

  if (voltage < 9.0) {
    Serial.printf("Battery voltage too low %f\n", voltage);
  } else {
    Serial.printf("Battery voltage is good %f\n", voltage);
  }

  Serial.printf("motor spee %d\n", motor.getSpeed());
}

void loop() {}
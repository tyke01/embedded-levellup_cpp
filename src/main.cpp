#include <Arduino.h>

struct Motor {
  bool enabled;
  int speed;
};

struct Example {
  bool flag;
  int number;
};

struct Bad {
  bool a;
  int x;
  bool b;
};

struct Good {
  int x;
  bool a;
  bool b;
};
struct robot1 {
  int speed;
  float temperature;
  bool enabled;
};
struct robot2 {
  bool enabled;
  int speed;
  float temperature;
};


Motor leftMotor;

void setup() {
  Serial.begin(115200);
  Serial.printf("sizeof int %d\n", sizeof(int));
  Serial.printf("sizeof bool %d\n", sizeof(bool));
  Serial.printf("sizeof Motor %d\n", sizeof(Motor));

  Serial.printf("sizeof Example %d\n", sizeof(Example));
  Serial.printf("sizeof Bad %d\n", sizeof(Bad));
  Serial.printf("sizeof Good %d\n", sizeof(Good));

  Serial.printf("sizeof robot1 %d\n", sizeof(robot1));
  Serial.printf("sizeof robot2 %d\n", sizeof(robot2));
}

void loop() {}
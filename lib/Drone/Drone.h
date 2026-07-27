#pragma once
struct Attitude {
  float roll;
  float pitch;
  float yaw;
};

class Drone {
private:
  float voltage;
  Attitude attitude;

public:
//   Drone();
  float getVoltage();
  //   void getAttitude(Attitude);
  Attitude getAttitude();
  void startMotors();
  void emergencyStop();
  void landDrone();
};

#include "Drone.h"

float Drone::getVoltage() {
    voltage = 12.6;
    return voltage;
}


void Drone::emergencyStop(){
    int speed = 0;
    bool disabled = true;
}
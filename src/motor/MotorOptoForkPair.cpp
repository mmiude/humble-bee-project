//
// Created by Mmiud on 10/21/2026.
//

#include "MotorOptoForkPair.h"

MotorOptoForkPair::MotorOptoForkPair(uint8_t motorPin1, uint8_t motorPin2, uint8_t motorPin3, uint8_t motorPin4, uint8_t optoForkPin) :
motor(motorPin1, motorPin2, motorPin3, motorPin4), optoFork(optoForkPin, true, false, true) {

    calibrated = false;
    totalStepCount = 0;
}

bool MotorOptoForkPair::calibrate() {
    totalStepCount = 0;
    int edgeDetectionCount = 0;
    bool edgeDetected = false;
    int lastState = optoFork();

    if (lastState == 0) motor.runMotor(1000, false); // needs to be tested. idea if the wedge is on the opto fork when started...

    while (edgeDetectionCount < 3) {
        motor.runMotor(1, true);
        int currentState = optoFork();
        if (currentState == 0 && lastState == 1) {
            //std::cout << "edge detected" << std::endl;
            ++edgeDetectionCount;
            edgeDetected = true;
        }
        if (edgeDetected) ++totalStepCount;
        lastState = currentState;
    }
    totalStepCount = totalStepCount / 2;
    //std::cout << "total step count: " << totalStepCount << std::endl;
    calibrated = true;
    return true;
}

void MotorOptoForkPair::move(int steps, bool dirClockWise) {
    if (calibrated) motor.runMotor(steps, dirClockWise);
    else std::cout << "motor opto fork pair not calibrated" << std::endl;
}

int MotorOptoForkPair::getTotalStepCount() const {
    return totalStepCount;
}

bool MotorOptoForkPair::isCalibrated() const {
    return calibrated;
}

//
// Created by Mmiud on 10/21/2026.
//

#include "MotorOptoForkPair.h"

MotorOptoForkPair::MotorOptoForkPair(uint8_t motorPin1, uint8_t motorPin2, uint8_t motorPin3, uint8_t motorPin4, uint8_t optoForkPin) :
motor(motorPin1, motorPin2, motorPin3, motorPin4), optoFork(optoForkPin, true, false, true) {

    calibrated = false;
    totalStepCount = 0;
    currentStep = 0;

}

bool MotorOptoForkPair::calibrate() {
    int edgeDetectionCount = 0;
    bool edgeDetected = false;
    int lastState = optoFork();

    if (lastState == 0) motor.runMotor(2000, false); // needs to be tested. idea if the wedge is on the opto fork when started...

    while (edgeDetectionCount < 3) {
        motor.runMotor(1, true);
        ++currentStep;
        int currentState = optoFork();
        if (currentState == 0 && lastState == 1 || currentState == 1 && lastState == 0 && edgeDetected) {
            ++edgeDetectionCount;
            edgeDetected = true;
        }
        if (edgeDetected) totalStepCount += currentStep;
        lastState = currentState;
    }
    std::cout << "total step count: " << totalStepCount << std::endl; // todo think about who needs to own total step count and calibration state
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

//
// Created by Mmiud on 10/21/2026.
//

#ifndef HUMBLE_BEE_PROJECT_MOTOROPTOFORKPAIR_H
#define HUMBLE_BEE_PROJECT_MOTOROPTOFORKPAIR_H

#include <cstdint>
#include <iostream>
#include "GPIOPin.h"
#include "StepperMotor.h"

class MotorOptoForkPair {
public:
    MotorOptoForkPair(uint8_t motorPin1, uint8_t motorPin2, uint8_t motorPin3, uint8_t motorPin4, uint8_t optoForkPin);
    ~MotorOptoForkPair() = default;

    bool calibrate();
    void move(int steps, bool dirClockWise);
    int getTotalStepCount() const;
    bool isCalibrated() const;

private:
    StepperMotor motor;
    GPIOPin optoFork;

    bool calibrated;
    int totalStepCount;
};


#endif //HUMBLE_BEE_PROJECT_MOTOROPTOFORKPAIR_H

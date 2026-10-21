//
// Created by Mmiud on 10/21/2026.
//

#ifndef HUMBLE_BEE_PROJECT_STEPPERMOTOR_H
#define HUMBLE_BEE_PROJECT_STEPPERMOTOR_H

#include "GPIOPin.h"
#include "FreeRTOS.h"
#include "task.h"
#include "projdefs.h"
#include <cstdint>

class StepperMotor {
public:
    StepperMotor(uint8_t pin1, uint8_t pin2, uint8_t pin3, uint8_t pin4);
    ~StepperMotor() = default;

    void runMotor(uint32_t steps, bool dirClockWise);

private:
    GPIOPin pin_1;
    GPIOPin pin_2;
    GPIOPin pin_3;
    GPIOPin pin_4;
    uint32_t currentIndex;

    void setMotorPins(uint8_t index);
};


#endif //HUMBLE_BEE_PROJECT_STEPPERMOTOR_H

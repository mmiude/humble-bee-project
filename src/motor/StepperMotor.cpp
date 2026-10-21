//
// Created by Mmiud on 10/21/2026.
//

#include "StepperMotor.h"
#include "task.h"
#include "projdefs.h"

StepperMotor::StepperMotor(uint8_t pin1, uint8_t pin2, uint8_t pin3, uint8_t pin4) : pin_1(pin1, false, false, false),
pin_2(pin2, false, false, false), pin_3(pin3, false, false, false), pin_4(pin4, false, false, false) {

    pin_1(false);
    pin_2(false);
    pin_3(false);
    pin_4(false);

    currentIndex = 0;
}

void StepperMotor::runMotor(uint32_t steps, bool dirClockWise) {

    int dir = (dirClockWise) ? 1 : -1;

    for (int i = 0; i < steps; ++i) {
        currentIndex = (currentIndex + dir) % 8;
        if (currentIndex < 0) currentIndex += 8;
        setMotorPins(currentIndex);
        vTaskDelay(pdMS_TO_TICKS(2));
    }
}

void StepperMotor::setMotorPins(const uint8_t index) {

    const uint8_t step_sequence[8][4] = {
        {1, 0, 0, 0}, // 0 index
        {1, 1, 0, 0},
        {0, 1, 0, 0},
        {0, 1, 1, 0},
        {0, 0, 1, 0},
        {0, 0, 1, 1},
        {0, 0, 0, 1},
        {1, 0, 0, 1}  // 7 index
    };

    // set the motor pins according to index -> runMotor always makes sures that indices are between 0-7 according to current index.
    pin_1(step_sequence[index][0]);
    pin_2(step_sequence[index][1]);
    pin_3(step_sequence[index][2]);
    pin_4(step_sequence[index][3]);

}
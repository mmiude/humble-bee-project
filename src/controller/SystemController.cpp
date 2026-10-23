//
// Created by Mmiud on 10/23/2026.
//

#include "SystemController.h"

#include <utility>

SystemController::SystemController(std::shared_ptr<MotorUnitController> motorCont, const uint8_t optoForkPin1, const uint8_t optoForkPin2, QueueHandle_t controller_q) :
motorController(std::move(motorCont)), beeCounter(optoForkPin1, optoForkPin2), controller_queue(controller_q){
    task_handle = nullptr;
    xTaskCreate(SystemController::task_runner, "SYSTEM_CONTROLLER", 256, this, tskIDLE_PRIORITY + 2, &task_handle);
}

void SystemController::task_runner(void *params) {
    const auto instance = static_cast<SystemController*>(params);
    instance->run();
}

void SystemController::run() {

    while (true) {
        // block on queue with timeout (how often we want to read sensors) if (xQueueReceive(controller_queue, ) == pdPASS)
        // after if we read the sensors...
        // how often we want to send data to the cloud?
    }
}


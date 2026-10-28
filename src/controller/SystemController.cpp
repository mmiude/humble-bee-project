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
    SystemCommands event;
    while (true) {
        if (xQueueReceive(controller_queue, &event, pdMS_TO_TICKS(30000)) == pdPASS) {
            switch (event) {
                case SystemCommands::CollectionOn:
                    motorController->setPollenCollectionOn(true);
                    break;
                case SystemCommands::CollectionOff:
                    motorController->setPollenCollectionOn(false);
                    break;
                case SystemCommands::SwitchCompartment:
                    motorController->switchSamplingCompartment();
                    break;
                case SystemCommands::ResetCompartment:
                    motorController->resetSamplingCompartment();
                    break;
                case SystemCommands::CalibrateEntranceDisk:
                    motorController->calibrateEntranceDisk();
                    break;
                case SystemCommands::CalibrateSamplingCompartment:
                    motorController->calibrateSamplingCompartment();
                case SystemCommands::CalibrateAll:
                    motorController->calibrateAll();
                default:
                    std::cout << "unknown event received by system controller." << std::endl;
                    break;
            }
        }
        printf("\n ***** INFO ***** \n");
        std::cout << "Total bee count: " << beeCounter.getTotalBeeCount() << " | Free entrance count: " << beeCounter.getFreeBeeCount() << " | Filter entrance count: " << beeCounter.getFilterBeeCount() << std::endl;
        // read co2 sensor measurement value
    }
}

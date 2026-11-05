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

    // check system info from nvs -> if scheduling data found -> check next event

    systemCommand command;
    while (true) {
        if (xQueueReceive(controller_queue, &command, pdMS_TO_TICKS(200000)) == pdPASS) { // timeout here defines how often we want to read the sensors
            switch (command.type) {
                case CommandType::UPDATE_SCHEDULE:
                    activeScheduleId = command.schedule.scheduleId; // we probably need to check here if it has changed or not first...
                    events.assign(command.schedule.events, command.schedule.events + command.schedule.eventCount); // this is very much simplified now -> need to think about further...
                    // set the timer according to the first entry here
                    // save scheduling info to flash
                    break;
                case CommandType::RUN_NEXT_SCHEDULE_EVENT:
                    // this is sent through the timer
                    // run command and set the timer according to the next entry
                    break;
                case CommandType::CALIBRATE_SYSTEM:
                    // calibrate motors according to the motor id
                    break;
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

void SystemController::checkNextSchedulingEvent() {
    //check current RTC time from pico -> compare to event vector to see what is next event to execute -> set timer accordingly

}

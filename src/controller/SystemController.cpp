//
// Created by Mmiud on 10/23/2026.
//

#include "SystemController.h"

#include <algorithm>
#include <utility>
#include "PicoClock.h"

SystemController::SystemController(std::shared_ptr<MotorUnitController> motorCont, const uint8_t optoForkPin1, const uint8_t optoForkPin2, QueueHandle_t controller_q) :
motorController(std::move(motorCont)), beeCounter(optoForkPin1, optoForkPin2), controller_queue(controller_q){
    task_handle = nullptr;
    xTaskCreate(SystemController::task_runner, "SYSTEM_CONTROLLER", 256, this, tskIDLE_PRIORITY + 2, &task_handle);
    timer_handle = xTimerCreate("EVENT_TIMER", pdMS_TO_TICKS(1000), pdFALSE, this, SystemController::event_timer_callback);
}

void SystemController::event_timer_callback(TimerHandle_t xTimer) {
    auto instance = static_cast<SystemController*>(pvTimerGetTimerID(xTimer));
    systemCommand cmd = {.type = CommandType::RUN_NEXT_SCHEDULE_EVENT, .schedule{}};
    xQueueSendToBack(instance->controller_queue, &cmd, 0);
}

void SystemController::task_runner(void *params) {
    const auto instance = static_cast<SystemController*>(params);
    instance->run();
}

void SystemController::run() {

    // check system info from nvs -> if scheduling data found -> check next event
    motorController->calibrateEntranceDisk();
    systemCommand command;

    while (true) {
        if (xQueueReceive(controller_queue, &command, pdMS_TO_TICKS(200000)) == pdPASS) { // timeout here defines how often we want to read the sensors
            switch (command.type) {
                case CommandType::UPDATE_SCHEDULE:
                    activeScheduleId = command.schedule.scheduleId; // we probably need to check here if it has changed or not first...
                    events.assign(command.schedule.events, command.schedule.events + command.schedule.eventCount); // this is very much simplified now -> need to think about further...
                    std::ranges::sort(events, [] (const scheduleEvents &a, const scheduleEvents &b) {return a.start < b.start;}); // sort the vector
                    checkNextSchedulingEvent();
                    // set the timer according to the first entry here
                    // save scheduling info to flash
                    break;
                case CommandType::RUN_NEXT_SCHEDULE_EVENT:
                    checkNextSchedulingEvent();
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
    uint32_t currentTime = PicoClock::getUtcEpoch();

    if (const auto it = std::ranges::find_if(events, [currentTime] (const scheduleEvents &e) {return e.end > currentTime;}); it != events.end()) {
        std::cout << "current time: " << currentTime << " start: " << it->start << " end: " << it->end << "\n";
        if (currentTime >= it->start && currentTime < it->end ) {
            motorController->setPollenCollectionOn(true);
            uint32_t secondsToStopCollection = it->end - currentTime;
            std::cout << "setting collection on. timer time: " << secondsToStopCollection << "\n";
            xTimerChangePeriod(timer_handle, pdMS_TO_TICKS(secondsToStopCollection * 1000), 0);
        } else if (currentTime < it->start) {
            motorController->setPollenCollectionOn(false);
            uint32_t secondsToStartCollection = it->start - currentTime;
            std::cout << "setting collection off. timer time: " << secondsToStartCollection << "\n";
            xTimerChangePeriod(timer_handle, pdMS_TO_TICKS(secondsToStartCollection * 1000), 0);
        }
    } else {
        events.clear();
        std::cout << "no more events to schedule. vector size: " << events.size() << std::endl;
        motorController->setPollenCollectionOn(false);
    }
}

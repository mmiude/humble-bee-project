//
// Created by Mmiud on 10/23/2026.
//

#include "SystemController.h"

#include <algorithm>
#include <utility>
#include "PicoClock.h"

SystemController::SystemController(std::shared_ptr<MotorUnitController> motorCont, const uint8_t optoForkPin1, const uint8_t optoForkPin2, QueueHandle_t controller_q, QueueHandle_t cloud_q) :
motorController(std::move(motorCont)), beeCounter(optoForkPin1, optoForkPin2), controller_queue(controller_q), cloud_queue(cloud_q){
    task_handle = nullptr;
    dataSendingInterval = 0;
    xTaskCreate(SystemController::task_runner, "SYSTEM_CONTROLLER", 256, this, tskIDLE_PRIORITY + 2, &task_handle);
    timer_handle_s = xTimerCreate("SCHEDULING_TIMER", pdMS_TO_TICKS(1000), pdFALSE, this, SystemController::scheduling_timer_callback);
    timer_handle_i = xTimerCreate("INTERVAL_TIMER", pdMS_TO_TICKS(1000), pdFALSE, this, SystemController::sending_interval_timer_callback);
    timer_handle_p = xTimerCreate("SENSOR_TIMER", pdMS_TO_TICKS(30000), pdTRUE, this, SystemController::sensor_poll_timer_callback);
}

void SystemController::scheduling_timer_callback(TimerHandle_t xTimer) {
    auto instance = static_cast<SystemController*>(pvTimerGetTimerID(xTimer));
    controllerEvent event = {.type = SystemEvent::RUN_NEXT_SCHEDULE_EVENT, .time = 0};
    xQueueSendToBack(instance->controller_queue, &event, 0);
}

void SystemController::sending_interval_timer_callback(TimerHandle_t xTimer) {
    auto instance = static_cast<SystemController*>(pvTimerGetTimerID(xTimer));
    controllerEvent event = {.type = SystemEvent::SEND_DATA, .time = 0};
    xQueueSendToBack(instance->controller_queue, &event, 0);
}

void SystemController::sensor_poll_timer_callback(TimerHandle_t xTimer) {
    auto instance = static_cast<SystemController*>(pvTimerGetTimerID(xTimer));
    controllerEvent event = {.type = SystemEvent::READ_SENSOR, .time = 0};
    xQueueSendToBack(instance->controller_queue, &event, 0);
}

void SystemController::task_runner(void *params) {
    const auto instance = static_cast<SystemController*>(params);
    instance->run();
}

void SystemController::run() {

    //check system info from nvs -> if scheduling data found -> check next event
    //check if calibration is needed -> if not calibrated -> calibrate -> after calibration is done send notification to cloud
    //motorController->calibrateEntranceDisk();
    controllerEvent event{};
    cloudEvent data{};

    while (true) {
        if (xQueueReceive(controller_queue, &event, portMAX_DELAY) == pdPASS) { // timeout here defines how often we want to read the sensors
            switch (event.type) {
                case SystemEvent::COLLECTION_ON:
                    events.push_back(event);
                    break;
                case SystemEvent::COLLECTION_OFF:
                    events.push_back(event);
                    break;
                case SystemEvent::ALL_EVENTS_RECEIVED:
                    printf("received all events.\n");
                    std::ranges::sort(events, [] (const controllerEvent &a, const controllerEvent &b) {return a.time < b.time;});
                    deletePastEvents();
                    checkNextEvent();
                    break;
                case SystemEvent::RUN_NEXT_SCHEDULE_EVENT:
                    checkNextEvent();
                    break;
                case SystemEvent::CALIBRATE_SYSTEM:
                    // calibrate motors according to the motor id
                    printf("Calibrating system.\n");
                    // motorController->calibrateEntranceDisk();
                    break;
                case SystemEvent::SET_INTERVAL:
                    printf("setting new interval: %lu\n", event.sendData.interval);
                    if (!setNewInterval(event.sendData.start)) printf("[ERROR]: failed to set new interval."); // here we would change the auto reload timer time once
                    dataSendingInterval = event.sendData.interval * 1000;
                    break;
                case SystemEvent::SEND_DATA:
                    data = {.type = SystemEvent::SENSOR_DATA, .sensor = {.co2 = 0, .traffic = beeCounter.getTotalBeeCount()}};
                    printf("sending data from controller to cloud\n");
                    xQueueSendToBack(cloud_queue, &data, 0);
                    xTimerChangePeriod(timer_handle_i, pdMS_TO_TICKS(dataSendingInterval), 0); // if only one interval we don't need this
                    break;
                case SystemEvent::READ_SENSOR:
                    printf("reading sensors\n");
                    // read co2 sensor
                    break;
                default:
                    std::cout << "unknown event received by system controller." << std::endl;
                    break;
            }
        }
    }
}

void SystemController::checkNextEvent() {
    uint32_t currentTime = PicoClock::getUtcEpoch();
    std::cout << "current time: " << currentTime << "\n";

    // check if events is not empty and first event time is bigger then current
    if (events.empty()) printf("no more events pending.\n");

    else {
        controllerEvent e = events.front();
        if (e.time > currentTime) {
            const auto timer_t = (e.time - currentTime) * 1000;

            if (e.type == SystemEvent::COLLECTION_ON) {
                printf("turn pollen collection off. Timer running in %lu secs\n", timer_t / 1000);
                //motorController->setPollenCollectionOn(false);
                xTimerChangePeriod(timer_handle_s, pdMS_TO_TICKS(timer_t), 0);
            }
            else if (e.type == SystemEvent::COLLECTION_OFF) {
                printf("turn pollen collection on. Timer running in %lu secs\n", timer_t / 1000);
                //motorController->setPollenCollectionOn(true);
                xTimerChangePeriod(timer_handle_s, pdMS_TO_TICKS(timer_t), 0);
            }
        }
        else printf("undefined event type.\n");
        events.pop_front();
    }
    printf("events left: %d\n", events.size());
}

void SystemController::deletePastEvents() {
    uint32_t currentTime = PicoClock::getUtcEpoch();

    for (auto it = events.begin(); it != events.end();) {
        if (it->time < currentTime) it = events.erase(it);
        else ++it;
    }
}

bool SystemController::setNewInterval(uint32_t start_t) {
    uint32_t currentTime = PicoClock::getUtcEpoch();
    if (start_t <= currentTime) return false;
    uint32_t timer_t = (start_t - currentTime) * 1000;
    printf("setting up data sending timer to trigger: %lu\n", timer_t);
    xTimerChangePeriod(timer_handle_i, timer_t, 0);
    return true;
}
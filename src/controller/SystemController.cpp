//
// Created by Mmiud on 10/23/2026.
//

#include "SystemController.h"

#include <algorithm>
#include <utility>
#include <ctime>
#include <iostream>
#include <iomanip>

#include "PicoClock.h"

SystemController::SystemController(std::shared_ptr<MotorUnitController> motorCont, std::shared_ptr<ISensors> sensor, const uint8_t optoForkPin1, const uint8_t optoForkPin2, QueueHandle_t controller_q, QueueHandle_t cloud_q, EventGroupHandle_t event_g) :
motorController(std::move(motorCont)), co2Sensor(std::move(sensor)), beeCounter(optoForkPin1, optoForkPin2), controller_queue(controller_q), cloud_queue(cloud_q), event_group(event_g){
    task_handle = nullptr;
    xTaskCreate(SystemController::task_runner, "SYSTEM_CONTROLLER", 256, this, tskIDLE_PRIORITY + 2, &task_handle);
    timer_handle_s = xTimerCreate("SCHEDULING_TIMER", pdMS_TO_TICKS(1000), pdFALSE, this, SystemController::scheduling_timer_callback);
    timer_handle_i = xTimerCreate("INTERVAL_TIMER", pdMS_TO_TICKS(900000), pdTRUE, this, SystemController::sending_interval_timer_callback);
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

    // set event bit according to calibration status
    xEventGroupSetBits(event_group, SYSTEM_NOT_CALIBRATED);
    xTimerStart(timer_handle_i, 0);

    while (true) {
        if (xQueueReceive(controller_queue, &event, portMAX_DELAY) == pdPASS) { // timeout here defines how often we want to read the sensors
            switch (event.type) {
                case SystemEvent::COLLECTION_ON: {
                    auto it = std::ranges::find_if(events, [event] (const controllerEvent e) {return event.type == e.type && event.time == e.time;});
                    if (it != events.end()) printf("Duplicate event received.\n");
                    else events.push_back(event);
                    break;
                }
                case SystemEvent::COLLECTION_OFF: {
                    auto it = std::ranges::find_if(events, [event] (const controllerEvent e) {return event.type == e.type && event.time == e.time;});
                    if (it != events.end()) printf("Duplicate event received.\n");
                    else events.push_back(event);
                    break;
                }
                case SystemEvent::ALL_EVENTS_RECEIVED:
                    printf("received all events.\n");
                    std::ranges::sort(events, [] (const controllerEvent &a, const controllerEvent &b) {return a.time < b.time;});
                    deletePastEvents();
                    if (xTimerIsTimerActive(timer_handle_s) == pdFALSE) checkNextEvent(); // only check next event if timer is NOT active
                    break;
                case SystemEvent::DELETE_ALL_EVENTS:
                    events.clear();
                    printf("deleted all events from queue. size: %d\n", events.size());
                    xTimerStop(timer_handle_s, 0); // stop timer if all events are deleted -> will be restarted after new events have arrived
                    break;
                case SystemEvent::RUN_NEXT_SCHEDULE_EVENT:
                    checkNextEvent();
                    break;
                case SystemEvent::CALIBRATE_SYSTEM:
                    // calibrate motors according to the motor id
                    printf("Calibrating system.\n");
                    // motorController->calibrateEntranceDisk();
                    break;
                case SystemEvent::CALIBRATE_CO2_SENSOR:
                    printf("Calibrating process started. Sensor needs to be exposed to fresh air untile calibration process is completed.\n");
                    co2Sensor->calibrateSensor();
                    break;
                case SystemEvent::SET_INTERVAL:
                    printf("setting new sending interval: %lu\n", event.time);
                    xTimerChangePeriod(timer_handle_i, pdMS_TO_TICKS(event.time * 1000), 0); // changes the sending interval and starts interval timer
                    break;
                case SystemEvent::SEND_DATA:
                    data = {.type = SystemEvent::SENSOR_DATA, .sensor = {.co2 = co2Sensor->readMeasurementValue(), .traffic = beeCounter.getTotalBeeCount()}};
                    printf("Sensor data: co2: %.2f traffic: %d\n", data.sensor.co2, data.sensor.traffic);
                    xQueueSendToBack(cloud_queue, &data, 0);
                    break;
                case SystemEvent::REQUEST_TRANSMIT:
                    data = {.type = SystemEvent::SENSOR_DATA, .sensor = {.co2 = co2Sensor->readMeasurementValue(), .traffic = beeCounter.getTotalBeeCount()}};
                    printf("Manuel transmit request received...\n");
                    xQueueSendToBack(cloud_queue, &data, 0);
                    xTimerReset(timer_handle_i, 0); // if we request data send manually from shell we reset the sending timer so it fires again after set interval
                case SystemEvent::READ_SENSOR: // eventually we probably want to read co2 level with specified interval and send multiple entries to cloud...
                    printf("reading sensors\n");
                    // read co2 sensor
                    break;
                case SystemEvent::REQUEST_CURRENT_EVENTS:
                    for (auto &e : events) {
                        auto time = static_cast<time_t>(e.time);
                        std::tm *t = std::gmtime(&time);
                        if (e.type == SystemEvent::COLLECTION_ON) {
                            std::cout << "COLLECTION ON: " << std::put_time(t, "%d-%m-%Y %H:%M:%S") << std::endl;
                        } else std::cout << "COLLECTION OFF: " << std::put_time(t, "%d-%m-%Y %H:%M:%S") << std::endl;
                    }
                    break;
                default:
                    std::cout << "unknown event received by system controller." << std::endl;
                    break;
            }
        }
    }
}

void SystemController::checkNextEvent() {

    if (events.empty()) printf("no more events pending.\n");

    else {
        uint32_t currentTime = PicoClock::getUtcEpoch();
        std::cout << "current time: " << currentTime << "\n";

        while (!events.empty() && events.front().time <= currentTime) { // if we have missed starting time we pop old one away and take next one.
            printf("event: %d has passed. taking next one\n", events.front().type);
            events.pop_front();
        }

        auto e = events.front();
        events.pop_front();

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
    printf("events left: %d\n", events.size());
}

void SystemController::deletePastEvents() {
    uint32_t currentTime = PicoClock::getUtcEpoch();

    for (auto it = events.begin(); it != events.end();) {
        if (it->time < currentTime) it = events.erase(it);
        else ++it;
    }
}


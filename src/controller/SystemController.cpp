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
    xTaskCreate(SystemController::task_runner, "SYSTEM_CONTROLLER", 256 * 4, this, tskIDLE_PRIORITY + 2, &task_handle);
    timer_handle_s = xTimerCreate("SCHEDULING_TIMER", pdMS_TO_TICKS(1000), pdFALSE, this, SystemController::scheduling_timer_callback);
    timer_handle_i = xTimerCreate("INTERVAL_TIMER", pdMS_TO_TICKS(900000), pdTRUE, this, SystemController::sending_interval_timer_callback);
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

void SystemController::task_runner(void *params) {
    const auto instance = static_cast<SystemController*>(params);
    instance->run();
}

void SystemController::run() {

    //check system info from nvs -> if scheduling data found -> check next event
    //check if calibration is needed -> if not calibrated -> calibrate -> after calibration is done send notification to cloud
    //motorController->calibrateEntranceDisk();
    co2Sensor->initSensor(); // makesure measurement mode is on and sensor is connected
    controllerEvent event{};
    cloudEvent data{};

    // if calibrated set calibration bit on
    xEventGroupSetBits(event_group, SYSTEM_NOT_CALIBRATED_BIT);
    xTimerStart(timer_handle_i, 0);

    while (true) {
        if (xQueueReceive(controller_queue, &event, portMAX_DELAY) == pdPASS) { // timeout here defines how often we want to read the sensors
            switch (event.type) {
                case SystemEvent::COLLECTION_ON: {
                    auto it = std::ranges::find_if(events, [event] (const controllerEvent e) {return event.type == e.type && event.time == e.time;});
                    if (it == events.end()) events.push_back(event);
                    break;
                }
                case SystemEvent::COLLECTION_OFF: {
                    auto it = std::ranges::find_if(events, [event] (const controllerEvent e) {return event.type == e.type && event.time == e.time;});
                    if (it == events.end()) events.push_back(event);
                    break;
                }
                case SystemEvent::ALL_EVENTS_RECEIVED:
                    //printf("received all events.\n");
                    std::ranges::sort(events, [] (const controllerEvent &a, const controllerEvent &b) {return a.time < b.time;});
                    deletePastEvents();
                    if (xTimerIsTimerActive(timer_handle_s) == pdFALSE) { // if timer is NOT active yet and motors are calibrated we start scheduling timer via checkNextEvent()
                        //printf("checking if motors are calibrated\n");
                        if (motorController->motorsCalibrated()) checkNextEvent();
                        else printf("[WARNING]: Motor's are not calibrated yet. Scheduling timer not yet started.\n");
                    }
                    break;
                case SystemEvent::DELETE_ALL_EVENTS:
                    events.clear();
                    printf("[SUCCESS]: Deleted all events from pending event queue.\n");
                    //printf("deleted all events from queue. size: %d\n", events.size());
                    xTimerStop(timer_handle_s, 0); // stop timer if all events are deleted -> will be restarted after new events have arrived
                    break;
                case SystemEvent::RUN_NEXT_SCHEDULE_EVENT:
                    checkNextEvent();
                    break;
                case SystemEvent::CALIBRATE_SYSTEM:
                    printf("Calibrating motor(s)...\n");
                    motorController->calibrateEntranceDisk();
                    if (xTimerIsTimerActive(timer_handle_s) == pdFALSE && !events.empty()) {
                        printf("[INFO]: Scheduling timer activated.\n");
                        checkNextEvent();
                    }
                    break;
                case SystemEvent::CALIBRATE_CO2_SENSOR:
                    printf("[INFO]: Calibrating process started. Sensor needs to be exposed to fresh air untile calibration process is completed.\n");
                    co2Sensor->calibrateSensor();
                    break;
                case SystemEvent::SET_INTERVAL:
                    printf("[SUCCESS]: Setting new transmit interval: %lu\n", event.time);
                    xTimerChangePeriod(timer_handle_i, pdMS_TO_TICKS(event.time * 1000), 0); // changes the sending interval and starts interval timer
                    break;
                case SystemEvent::SEND_DATA:
                    data = {.type = SystemEvent::SENSOR_DATA, .sensor = {.co2 = co2Sensor->readMeasurementValue(), .traffic = beeCounter.getTotalBeeCount()}};
                    printf("[INFO]: Co2 value: %.2f traffic: %d\n", data.sensor.co2, data.sensor.traffic);
                    xQueueSendToBack(cloud_queue, &data, 0);
                    break;
                case SystemEvent::REQUEST_TRANSMIT:
                    data = {.type = SystemEvent::SENSOR_DATA, .sensor = {.co2 = co2Sensor->readMeasurementValue(), .traffic = beeCounter.getTotalBeeCount()}};
                    printf("[INFO]: Manual transmit request received. Starting transmitting process...\n");
                    xQueueSendToBack(cloud_queue, &data, 0);
                    xTimerReset(timer_handle_i, 0); // if we request data send manually from shell we reset the sending timer so it fires again after set interval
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
                    std::cout << "[ERROR]: Unknown event received by system controller." << std::endl;
                    break;
            }
        }
    }
}

void SystemController::checkNextEvent() {

    if (events.empty()) {
        printf("[INFO]: No more scheduling events pending.\n");
        motorController->setPollenCollectionOn(false);
    }

    else {
        uint32_t currentTime = PicoClock::getUtcEpoch();
        //std::cout << "current time: " << currentTime << "\n";

        while (!events.empty() && events.front().time <= currentTime) { // if we have missed starting time we pop old one away and take next one.
            printf("[WARNING]: Scheduling event: %d has passed. Taking next one\n", events.front().type);
            events.pop_front();
        }

        auto e = events.front();
        events.pop_front();

        const auto timer_t = (e.time - currentTime) * 1000;

        if (e.type == SystemEvent::COLLECTION_ON) {
            printf("[INFO]: Scheduling timer updated: %lus. Entrance mode: [FREE]. \n", timer_t / 1000);
            motorController->setPollenCollectionOn(false);
            xTimerChangePeriod(timer_handle_s, pdMS_TO_TICKS(timer_t), 0);
        }
        else if (e.type == SystemEvent::COLLECTION_OFF) {
            printf("[INFO]: Scheduling timer updated: %lus. Entrance mode: [FILTER]\n", timer_t / 1000);
            motorController->setPollenCollectionOn(true);
            xTimerChangePeriod(timer_handle_s, pdMS_TO_TICKS(timer_t), 0);
        }
    }
    printf("[INFO]: Scheduling events left: %d\n", events.size());
}

void SystemController::deletePastEvents() {
    uint32_t currentTime = PicoClock::getUtcEpoch();

    for (auto it = events.begin(); it != events.end();) {
        if (it->time < currentTime) it = events.erase(it);
        else ++it;
    }
}


//
// Created by Mmiud on 10/23/2026.
//

#ifndef HUMBLE_BEE_PROJECT_SYSTEMCONTROLLER_H
#define HUMBLE_BEE_PROJECT_SYSTEMCONTROLLER_H

#include <deque>
#include <memory>
#include "MotorUnitController.h"
#include "ISensors.h"
#include "TrafficCounter.h"
#include "SystemTypes.h"
#include <vector>
#include "event_groups.h"

#include "timers.h"

class SystemController {
public:
     SystemController(std::shared_ptr<MotorUnitController> motorCont, std::shared_ptr<ISensors> sensor, uint8_t optoForkPin1, uint8_t optoForkPin2, QueueHandle_t controller_q, QueueHandle_t cloud_q, EventGroupHandle_t event_g);
     ~SystemController() = default;

private:
     static void scheduling_timer_callback(TimerHandle_t xTimer);
     static void sending_interval_timer_callback(TimerHandle_t xTimer);
     static void sensor_poll_timer_callback(TimerHandle_t xTimer);
     static void task_runner(void *params);
     void run();

     std::shared_ptr<MotorUnitController> motorController;
     std::shared_ptr<ISensors> co2Sensor;
     TrafficCounter beeCounter;

     QueueHandle_t controller_queue;
     QueueHandle_t cloud_queue;
     EventGroupHandle_t event_group;
     TaskHandle_t task_handle;
     TimerHandle_t timer_handle_s;
     TimerHandle_t timer_handle_i;
     TimerHandle_t timer_handle_p;

     std::deque<controllerEvent> events;

     void checkNextEvent();
     void deletePastEvents();
};


#endif //HUMBLE_BEE_PROJECT_SYSTEMCONTROLLER_H

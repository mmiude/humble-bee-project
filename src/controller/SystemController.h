//
// Created by Mmiud on 10/23/2026.
//

#ifndef HUMBLE_BEE_PROJECT_SYSTEMCONTROLLER_H
#define HUMBLE_BEE_PROJECT_SYSTEMCONTROLLER_H

#include <memory>
#include "MotorUnitController.h"
#include "TrafficCounter.h"
#include "SystemTypes.h"
#include <vector>

class SystemController {
public:
     SystemController(std::shared_ptr<MotorUnitController> motorCont, uint8_t optoForkPin1, uint8_t optoForkPin2, QueueHandle_t controller_q);
     ~SystemController() = default;

private:
     static void task_runner(void *params);
     void run();

     std::shared_ptr<MotorUnitController> motorController;
     TrafficCounter beeCounter;

     QueueHandle_t controller_queue;
     TaskHandle_t task_handle;

     uint32_t activeScheduleId;
     std::vector<scheduleEvents> events;

     void checkNextSchedulingEvent();

};


#endif //HUMBLE_BEE_PROJECT_SYSTEMCONTROLLER_H

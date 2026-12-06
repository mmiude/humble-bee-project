#include <iostream>
#include <sstream>
#include <memory>
#include <ctime>
#include <iomanip>
#include "FreeRTOS.h"
#include "task.h"
#include "semphr.h"
#include "hardware/gpio.h"
#include "hardware/rtc.h"
#include "pico/util/datetime.h"
#include "pico/stdlib.h"
#include "MotorOptoForkPair.h"
#include "MotorUnitController.h"
#include "TrafficCounter.h"
#include "SystemController.h"
#include "ISensors.h"
#include "Scd30.h"
#include "PicoI2C.h"
#include "CellularModem.h"
#include "PicoClock.h"
#include "JsonHandler.h"
#include <limits>
#include "Shell.h"
#include "MQTTCloud.h"


#include "hardware/timer.h"
extern "C" {
uint32_t read_runtime_ctr(void) {
    return timer_hw->timerawl;
}
}

// stack overflow check
extern "C" {
void vApplicationStackOverflowHook( TaskHandle_t xTask, char * pcTaskName ) {
    if (pcTaskName != NULL) panic("Stack overflow: %s",pcTaskName);
    else panic("Stack overflow of unnamed task");
}
}

int main()
{
    stdio_init_all();

    //printf("\nBoot\n");

    static motorUnitConf entranceDiskPins = {
        .motorPin1 = 2,
        .motorPin2 = 3,
        .motorPin3 = 6,
        .motorPin4 = 13,
        .optoForkPin = 16
    };

    static motorUnitConf samplingCompartmentPins = {
        .motorPin1 = 10,
        .motorPin2 = 9,
        .motorPin3 = 8,
        .motorPin4 = 7,
        .optoForkPin = 19
    };

    QueueHandle_t controller_queue = xQueueCreate(20, sizeof(controllerEvent));
    QueueHandle_t cloud_queue = xQueueCreate(10, sizeof(cloudEvent));
    EventGroupHandle_t event_bits = xEventGroupCreate();

    static auto motorController = std::make_shared<MotorUnitController>(entranceDiskPins, samplingCompartmentPins, 6, 108);
    static auto i2cBus = std::make_shared<PicoI2C>(1, 50000);
    static std::shared_ptr<ISensors> co2Sensor = std::make_shared<Scd30>(i2cBus, 0x61);
    static SystemController mainController(motorController, co2Sensor, 18, 17, controller_queue, cloud_queue, event_bits);
    static Shell shell(controller_queue, cloud_queue);
    static MQTTCloud cloud(event_bits, controller_queue, cloud_queue, "broker.hivemq.com", 	8883);

    vTaskStartScheduler();

    while(true){};
}



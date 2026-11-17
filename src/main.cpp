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
#include "CLoudCommunication.h"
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

void sensor_dummy(void *params) {

    vTaskDelay(3000);
    auto i2c_bus = std::make_shared<PicoI2C>(1, 50000);
    Scd30 sensor(i2c_bus, 0x61);

    while (true) {

        sensor.initSensor();
        vTaskDelay(3000);
        sensor.readMeasurementValue();
        vTaskDelay(1000);
    }
}

void modem_dummy(void *params) {

    vTaskDelay(3000);

    CellularModem modem(1, 4, 5, 115200);

    vTaskDelay(2000);

    while (true) {
        modem.sendAtCommand("AT");
        vTaskDelay(2000);
        modem.sendAtCommand("AT+CPIN?");
        vTaskDelay(2000);
        modem.sendAtCommand("ATI");
        vTaskDelay(2000);
        modem.sendAtCommand("AT+CGSN");
        vTaskDelay(2000);
        modem.sendAtCommand("AT+CGMI");
        vTaskDelay(20000);
    }
}


int main()
{
    stdio_init_all();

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

    QueueHandle_t controller_queue = xQueueCreate(5, sizeof(systemCommand));
    QueueHandle_t cloud_queue = xQueueCreate(3, sizeof(cloudCommand));

    static auto motorController = std::make_shared<MotorUnitController>(entranceDiskPins, samplingCompartmentPins, 6, 108);
    static SystemController mainController(motorController, 18, 17, controller_queue); // big opto fork pins will be changed still*/
    static Shell shell(controller_queue, cloud_queue);
    //static CloudCommunication cloud(cloud_queue);
    static MQTTCloud cloud(controller_queue, cloud_queue, "humbleBee/schedule", "192.168.1.123", 1883);

    printf("\nBoot\n");

    //xTaskCreate(sensor_dummy, "DUMMY_SENSOR", 256, NULL, tskIDLE_PRIORITY + 1, NULL);
    //xTaskCreate(modem_dummy, "DUMMY_MODEM", 256, NULL, tskIDLE_PRIORITY + 1, NULL);

    vTaskStartScheduler();

    while(true){};
}



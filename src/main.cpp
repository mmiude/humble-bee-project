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

void sensor_dummy(void *params) {

    vTaskDelay(3000);
    auto modem = CellularModem(1, 4, 5, 115200);

    if (int rc = modem.connectNetwork(); rc != -1) {
        vTaskDelay(10000);
        if (int rc =modem.connectSocket("1.1.1.1", 80) ; rc != -1) {
            std::string str = "GET / HTTP/1.1\r\nHost: 1.1.1.1\r\nConnection: close\r\n\r\n";
            std::vector<uint8_t> buffer(str.begin(), str.end());
            modem.write(buffer.data(), buffer.size(), 1000 );
            std::vector<uint8_t> response(1024);
            modem.read(response.data(), response.size(), 1000);
            std::string rsp(response.begin(), response.end());
            printf("response with tcp test: %s\n", rsp.c_str());
        } else printf("tcp connection fail.\n");

    } else printf("network connection fail.\n");
    vTaskDelay(10000);
    modem.disconnectSocket();
    vTaskDelay(3000);
    modem.disconnectNetwork();

    /*if (int rc = modem.connectNetwork(); rc == -1) printf("error while connecting network\n");
    else {
        vTaskDelay(15000);
        if (int rc = modem.connectSocket("1.1.1.1", 80); rc == -1) printf("error while connecting tcp socket\n");
    }*/

    while (true) {
        vTaskDelay(3000);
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
    static MQTTCloud cloud(controller_queue, cloud_queue, "humbleBee/schedule", "humbleBee/time", "broker.hivemq.com", 	8883);

    printf("\nBoot\n");

    //xTaskCreate(sensor_dummy, "DUMMY_SENSOR", 256 * 2, NULL, tskIDLE_PRIORITY + 1, NULL);
    vTaskStartScheduler();

    while(true){};
}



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

/*static bool display_formatted_epoch_time(uint32_t unixEpochSeconds) {
    std::time_t epoch_s = static_cast<std::time_t>(unixEpochSeconds);

    std::tm* calenderInfo = std::gmtime(&epoch_s);

    std::cout << "current time: " << std::put_time(calenderInfo, "%d-%m-%Y %H:%M:%S") << std::endl;

    if (!calenderInfo) return false;

    datetime_t dt = {
        .year = static_cast<int16_t>(calenderInfo->tm_year + 1900),
        .month = static_cast<int8_t>(calenderInfo->tm_mon + 1),
        .day = static_cast<int8_t>(calenderInfo->tm_mday),
        .dotw = static_cast<int8_t>(calenderInfo->tm_wday),
        .hour = static_cast<int8_t>(calenderInfo->tm_hour),
        .min = static_cast<int8_t>(calenderInfo->tm_min),
        .sec = static_cast<int8_t>(calenderInfo->tm_sec)
    };
    rtc_init();
    return rtc_set_datetime(&dt); // should sleep 64 micro seconds after -> then safe to call rtc_get_datetime()
}

static uint32_t get_current_time_from_pico() {
    datetime_t dt;
    if (!rtc_get_datetime(&dt)) std::cout << "RTC not running" << std::endl;

    std::tm tm{};
    tm.tm_year = dt.year - 1900;
    tm.tm_mon = dt.month - 1;
    tm.tm_mday = dt.day;
    tm.tm_wday = dt.dotw;
    tm.tm_hour = dt.hour;
    tm.tm_min = dt.min;
    tm.tm_sec = dt.sec;
    tm.tm_isdst = 0; // not daylight saving

    std::cout << "Pico's current time: " << std::put_time(&tm, "%d-%m-%Y %H:%M:%S") << std::endl;

    std::time_t t = std::mktime(&tm);

    return static_cast<uint32_t>(t);
}*/

void dummy_task(void *params) {

    PicoClock::init();
    auto controller_q = static_cast<QueueHandle_t>(params);
    std::string command;
    uint32_t epoch_s;
    systemCommand commandToSend;

    while (true) {
        std::cout << "Enter command: SET/GET/JSON : " << std::flush;
        if (std::cin >> command) {
            if (command == "SET" || command == "set") {
                std::cout << "enter current time: ";
                std::cin >> epoch_s;
                std::cin.clear();
                PicoClock::setUtcEpoch(epoch_s);
                //xQueueSendToBack(controller_q, &commandToSend, 0);
            }
            else if (command == "GET") {
                uint32_t epoch_seconds = PicoClock::getUtcEpoch();
                std::cout << "current pico time in epoch seconds: " << epoch_seconds << std::endl;
                if (auto t = PicoClock::getUtcTm(); t != std::nullopt) {
                    std::tm tm = t.value();
                    char buffer[64];
                    if (std::strftime(buffer, sizeof(buffer), "%d-%m-%Y %H:%M:%S", &tm)) {
                        std::cout << "Pico time: " << buffer << std::endl;
                    }
                }
            }
            else if (command == "JSON" || command == "json") {
                //xQueueSendToBack(controller_q, &commandToSend, 0);
            }
            else std::cout << "Unknown command. try again." << std::endl;
        }
        vTaskDelay(pdMS_TO_TICKS(20));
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

    static auto motorController = std::make_shared<MotorUnitController>(entranceDiskPins, samplingCompartmentPins, 6, 108);
    static SystemController mainController(motorController, 18, 17, controller_queue); // big opto fork pins will be changed still*/

    printf("\nBoot\n");

    xTaskCreate(dummy_task, "DUMMY", 256, controller_queue, tskIDLE_PRIORITY + 1, NULL);
    //xTaskCreate(sensor_dummy, "DUMMY_SENSOR", 256, NULL, tskIDLE_PRIORITY + 1, NULL);
    //xTaskCreate(modem_dummy, "DUMMY_MODEM", 256, NULL, tskIDLE_PRIORITY + 1, NULL);

    vTaskStartScheduler();

    while(true){};
}



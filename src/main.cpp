#include <iostream>
#include <sstream>
#include <memory>
#include "FreeRTOS.h"
#include "task.h"
#include "semphr.h"
#include "hardware/gpio.h"
#include "pico/stdlib.h"
#include "MotorOptoForkPair.h"
#include "MotorUnitController.h"
#include "TrafficCounter.h"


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


void dummy_task(void *params) {

    //const uint opto_gpio_pin = 16;
    int sw_0 = 9;
    int sw_2 = 7;
    int sw_1 = 8;

    gpio_init(sw_0);
    gpio_set_dir(sw_0, GPIO_IN);
    gpio_pull_up(sw_0);

    gpio_init(sw_2);
    gpio_set_dir(sw_2, GPIO_IN);
    gpio_pull_up(sw_2);

    gpio_init(sw_1);
    gpio_set_dir(sw_1, GPIO_IN);
    gpio_pull_up(sw_1);

    //MotorOptoForkPair motor(2, 3, 6, 13, 16);
    auto entranceDisk = std::make_unique<MotorOptoForkPair>(2, 3, 6, 13, 16);
    auto  samplingComp = std::make_unique<MotorOptoForkPair>(22, 21, 20, 19, 18);

    MotorUnitController motorController((std::move(entranceDisk)), (std::move(samplingComp)), 6, 0.20);
    TrafficCounter beeCounter(4, 5);

    while (true) {
        if (!gpio_get(sw_0)) {
            while (!gpio_get(sw_0));
            motorController.calibrateEntranceDisk();
        }
        if (!gpio_get(sw_2)) {
            while (!gpio_get(sw_2));
            motorController.setEnteringMode(EntranceMode::PollenCollectionOff);
        }
        if (!gpio_get(sw_1)) {
            while (!gpio_get(sw_1));
            motorController.setEnteringMode(EntranceMode::PollenCollectionOn);
        }
        vTaskDelay(pdMS_TO_TICKS(500));
    }
}



int main()
{
    stdio_init_all();

    printf("\nBoot\n");

    xTaskCreate(dummy_task, "DUMMY", 256, NULL, tskIDLE_PRIORITY + 1, NULL);

    vTaskStartScheduler();

    while(true){};
}



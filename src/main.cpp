#include <iostream>
#include <sstream>
#include "FreeRTOS.h"
#include "task.h"
#include "semphr.h"
#include "hardware/gpio.h"
#include "pico/stdlib.h"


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

SemaphoreHandle_t count_trigger;

static void callback_function(uint gpio_num, uint32_t events) {
    BaseType_t xHigerPriorityTaskWoken = pdFALSE;

    if (gpio_get(gpio_num) == 1) xSemaphoreGive(count_trigger);
    else printf("triggered as 0\n");

    portYIELD_FROM_ISR(xHigerPriorityTaskWoken);
}

void dummy_task(void *params) {

    uint bee_count = 0;
    const uint gpio_pin = 16;

    gpio_init(gpio_pin);
    gpio_set_dir(gpio_pin, GPIO_IN);
    gpio_pull_up(gpio_pin);

    gpio_set_irq_enabled_with_callback(gpio_pin, GPIO_IRQ_EDGE_RISE, true, callback_function);
    gpio_set_irq_enabled(gpio_pin, GPIO_IRQ_EDGE_RISE, true);

    while (true) {
        std::cout << "GPIO: " << gpio_get(gpio_pin) << std::endl;
        if (xSemaphoreTake (count_trigger, portMAX_DELAY) == pdTRUE) {
            std::cout << "Bee count: " << ++bee_count << std::endl;
        }
    }
}



int main()
{
    stdio_init_all();

    printf("\nBoot\n");

    count_trigger = xSemaphoreCreateBinary();
    xTaskCreate(dummy_task, "DUMMY", 256, NULL, tskIDLE_PRIORITY + 1, NULL);

    vTaskStartScheduler();

    while(true){};
}



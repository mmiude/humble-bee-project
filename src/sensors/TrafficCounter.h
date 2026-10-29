//
// Created by Mmiud on 10/22/2026.
//

#ifndef HUMBLE_BEE_PROJECT_TRAFFICCOUNTER_H
#define HUMBLE_BEE_PROJECT_TRAFFICCOUNTER_H

#include <cstdint>
#include <iostream>
#include <hardware/irq.h>
#include <string>
#include "hardware/gpio.h"
#include "GPIOPin.h"
#include "FreeRTOS.h"
#include "queue.h"

class TrafficCounter {
public:
    TrafficCounter(uint8_t pin1, uint8_t pin2);
    ~TrafficCounter() = default;

    int getTotalBeeCount() const;
    int getFreeBeeCount() const;
    int getFilterBeeCount() const;
    void resetBeeCounter();

private:
    static void traffic_detection_irq_callback(uint gpio, uint32_t events);
    static void task_runner(void *params);

    void trafficCounterInterruptHandler(uint pin) const;
    void run();

    GPIOPin freeEntranceCounter;
    GPIOPin filterEntranceCounter;

    TaskHandle_t task_handle;
    QueueHandle_t counter_q;

    int freeEntranceBeeCount;
    int filterEntranceBeeCount;
};


#endif //HUMBLE_BEE_PROJECT_TRAFFICCOUNTER_H

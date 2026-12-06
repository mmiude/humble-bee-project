//
// Created by Mmiud on 10/22/2026.
//

#include "TrafficCounter.h"

static TrafficCounter *counter;

TrafficCounter::TrafficCounter(uint8_t pin1, uint8_t pin2) : freeEntranceCounter(pin1, true, true, true), filterEntranceCounter(pin2, true, true, true) {
    task_handle = nullptr;
    counter_q = xQueueCreate(10, sizeof(uint));
    counter = this;

    gpio_set_irq_enabled_with_callback(pin1, GPIO_IRQ_EDGE_RISE, true, &traffic_detection_irq_callback);
    gpio_set_irq_enabled_with_callback(pin2, GPIO_IRQ_EDGE_RISE, true, &traffic_detection_irq_callback);

    xTaskCreate(TrafficCounter::task_runner, "BEE_COUNTER", 256, this, tskIDLE_PRIORITY + 1, &task_handle);

    freeEntranceBeeCount = 0;
    filterEntranceBeeCount = 0;
}

void TrafficCounter::traffic_detection_irq_callback(uint gpio, uint32_t events) {
    if(counter) {
        counter->trafficCounterInterruptHandler(gpio);
    }
}

void TrafficCounter::trafficCounterInterruptHandler(const uint pin) const {
    BaseType_t xHigherPriorityTaskWoken = pdFALSE;

    xQueueSendFromISR(counter_q, &pin, &xHigherPriorityTaskWoken);

    portYIELD_FROM_ISR(xHigherPriorityTaskWoken);
}

void TrafficCounter::task_runner(void *params) {
    const auto instance = static_cast<TrafficCounter*>(params);
    instance->run();
}

void TrafficCounter::run() {
    uint pinNr;
    TickType_t last_update = 0;

    while (true) {
        if (xQueueReceive(counter_q, &pinNr, portMAX_DELAY) == pdPASS) {
            if (xTaskGetTickCount() - last_update > pdMS_TO_TICKS(1000)) {
                last_update = xTaskGetTickCount();
                if (pinNr == static_cast<uint>(freeEntranceCounter.getPin())) ++freeEntranceBeeCount;
                else if (pinNr == static_cast<uint>(filterEntranceCounter.getPin())) ++filterEntranceBeeCount;
                else std::cout << "unknown pin nr from isr" << std::endl;
            }
        }
        //std::cout << "free count: " << freeEntranceBeeCount << std::endl;
        //std::cout << "filter count: " << filterEntranceBeeCount << std::endl;
    }
}

int TrafficCounter::getTotalBeeCount() const {
    return freeEntranceBeeCount + filterEntranceBeeCount;
}

int TrafficCounter::getFreeBeeCount() const {
    return freeEntranceBeeCount;
}

int TrafficCounter::getFilterBeeCount() const {
    return filterEntranceBeeCount;
}

void TrafficCounter::resetBeeCounter() {
    freeEntranceBeeCount = 0;
    filterEntranceBeeCount = 0;
}




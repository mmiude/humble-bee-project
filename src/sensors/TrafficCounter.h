//
// Created by Mmiud on 10/22/2026.
//

#ifndef HUMBLE_BEE_PROJECT_TRAFFICCOUNTER_H
#define HUMBLE_BEE_PROJECT_TRAFFICCOUNTER_H

#include <cstdint>
#include <iostream>
#include "GPIOPin.h"

class TrafficCounter {
public:
    TrafficCounter(uint8_t pin1, uint8_t pin2);
    ~TrafficCounter() = default;

    int getCurrentBeeCount() const;
    void resetBeeCounter();

private:
    GPIOPin freeEntranceCounter;
    GPIOPin filterEntranceCounter;

    int currentBeeCount;
};


#endif //HUMBLE_BEE_PROJECT_TRAFFICCOUNTER_H

//
// Created by Mmiud on 10/22/2026.
//

#include "TrafficCounter.h"

TrafficCounter::TrafficCounter(uint8_t pin1, uint8_t pin2) : freeEntranceCounter(pin1, true, true, true), filterEntranceCounter(pin2, true, true, true) {
    currentBeeCount = 0;

    // interrupt stuff here...
}

int TrafficCounter::getCurrentBeeCount() const {
    return currentBeeCount;
}

void TrafficCounter::resetBeeCounter() {
    currentBeeCount = 0;
}


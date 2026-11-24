//
// Created by Mmiud on 11/5/2026.
//

#ifndef HUMBLE_BEE_PROJECT_PICOCLOCK_H
#define HUMBLE_BEE_PROJECT_PICOCLOCK_H

#include <ctime>
#include <cstdint>
#include <optional>
#include "hardware/rtc.h"
#include "pico/util/datetime.h"
#include <string>

class PicoClock {
public:
    static void init();
    static bool setUtcEpoch(uint32_t epoch_s);
    static bool setUtcString(const std::string &modemTimeStr);
    static uint32_t getUtcEpoch();
    static std::optional<std::tm>getUtcTm();
};


#endif //HUMBLE_BEE_PROJECT_PICOCLOCK_H

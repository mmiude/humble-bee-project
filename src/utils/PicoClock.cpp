//
// Created by Mmiud on 11/5/2026.
//

#include "PicoClock.h"
#include <iostream>
#include <iomanip>

void PicoClock::init() {
    rtc_init();
}

bool PicoClock::setUtcEpoch(uint32_t epoch_s) {
    const auto epoch_sec = static_cast<std::time_t>(epoch_s);

    const std::tm* t = std::gmtime(&epoch_sec);

    //std::cout << "current time: " << std::put_time(t, "%d-%m-%Y %H:%M:%S") << std::endl;

    if (!t) return false;

    const datetime_t dt = {
        .year = static_cast<int16_t>(t->tm_year + 1900),
        .month = static_cast<int8_t>(t->tm_mon + 1),
        .day = static_cast<int8_t>(t->tm_mday),
        .dotw = static_cast<int8_t>(t->tm_wday),
        .hour = static_cast<int8_t>(t->tm_hour),
        .min = static_cast<int8_t>(t->tm_min),
        .sec = static_cast<int8_t>(t->tm_sec)
    };

    return rtc_set_datetime(&dt);
}

bool PicoClock::setUtcInts(const std::string &modemTimeStr) {
    //printf("utc string: %s\n", modemTimeStr.c_str());

    int year; int month; int day; int hour; int min; int sec; int tz;

    int parsed = sscanf(modemTimeStr.c_str(), "%d/%d/%d,%d:%d:%d%d", &year, &month, &day, &hour, &min, &sec, &tz);
    if (parsed < 6) {
        printf("[ERROR]: Failed to parse time string. Got %d values\n", parsed);
        return false;
    }

    std::tm t = {};
    t.tm_year = year + 100;
    t.tm_mon = month - 1;
    t.tm_mday = day;
    t.tm_hour = hour;
    t.tm_min = min;
    t.tm_sec = sec;

    auto epoch = std::mktime(&t);

    epoch -= 900 * tz;

    return setUtcEpoch(static_cast<uint32_t>(epoch));
}

uint32_t PicoClock::getUtcEpoch() {
    datetime_t dt;

    if (!rtc_get_datetime(&dt)) return 0;

    std::tm t{};
    t.tm_year = dt.year - 1900;
    t.tm_mon = dt.month - 1;
    t.tm_mday = dt.day;
    t.tm_wday = dt.dotw;
    t.tm_hour = dt.hour;
    t.tm_min = dt.min;
    t.tm_sec = dt.sec;
    t.tm_isdst = 0; // not daylight saving

    //std::cout << "Pico's current time: " << std::put_time(&t, "%d-%m-%Y %H:%M:%S") << std::endl;

    const std::time_t epoch_s = std::mktime(&t);

    return (epoch_s != -1) ? static_cast<uint32_t>(epoch_s) : 0;
}

std::optional<std::tm> PicoClock::getUtcTm() {
    const uint32_t epoch_s = getUtcEpoch();
    if (epoch_s == 0) return std::nullopt;

    const auto raw_time = static_cast<time_t>(epoch_s);
    std::tm *t = std::gmtime(&raw_time);

    if (!t) return std::nullopt;

    return *t; // we can use std::put_time(&t, "%d-%m-%Y %H:%M:%S) to format -> when formatting for logs check std::strftime
}
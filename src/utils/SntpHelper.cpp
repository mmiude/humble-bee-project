//
// Created by Mmiud on 11/10/2026.
//

#include "SntpHelper.h"
#include "PicoClock.h"
#include "pico/cyw43_arch.h"


void SntpHelper::setTimezone(int8_t offsetHours, int8_t offsetMinutes) {
    SntpHelper::timeZoneOffSetMins = (offsetHours * 60) + offsetMinutes;
}

void SntpHelper::addServer(const char *server) {
    sntp_setservername(SntpHelper::serverCount++, server);
}

void SntpHelper::startSntpSync() {
    PicoClock::init();
    sntp_setoperatingmode(SNTP_OPMODE_POLL);
    sntp_init();
}

void SntpHelper::setTimeSec(uint32_t sec) {
    PicoClock::setUtcEpoch(sec + (60 * SntpHelper::timeZoneOffSetMins));
}

//Function in lwip port include lwipopts.h
void sntpSetTime(uint32_t sec) {
    SntpHelper::setTimeSec(sec);
}

uint8_t SntpHelper::serverCount = 0;
int32_t SntpHelper::timeZoneOffSetMins = 0;
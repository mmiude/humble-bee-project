//
// Created by Mmiud on 11/10/2026.
//

#ifndef HUMBLE_BEE_PROJECT_SNTPHELPER_H
#define HUMBLE_BEE_PROJECT_SNTPHELPER_H

//#ifdef __cplusplus
//extern "C" {
//#endif

#include "lwip/apps/sntp.h"



//#ifdef __cplusplus
//}
//#endif


class SntpHelper {
public:
    //SntpHelper();
    //virtual ~SntpHelper();

    static void setTimezone(int8_t offsetHours, int8_t offsetMinutes);
    static void addServer(const char *server);
    static void startSntpSync();
    static void setTimeSec(uint32_t sec);

private:
    static uint8_t serverCount;
    static int32_t timeZoneOffSetMins;
};


#endif //HUMBLE_BEE_PROJECT_SNTPHELPER_H

//
// Created by Mmiud on 10/22/2026.
//

#ifndef HUMBLE_BEE_PROJECT_SYSTEMTYPES_H
#define HUMBLE_BEE_PROJECT_SYSTEMTYPES_H

#define MAX_SCHEDULING_EVENTS_PER_BATCH 28

#include <cstdint>

// event group bits
// 0-2 reserved for cloud events
#define SYSTEM_CALIBRATED_BIT (1U << 3)
#define SYSTEM_NOT_CALIBRATED_BIT (1U << 4)

enum class SystemEvent {
    CALIBRATE_SYSTEM,
    CALIBRATE_CO2_SENSOR,
    SET_INTERVAL,
    SEND_DATA,
    READ_SENSOR,
    RUN_NEXT_SCHEDULE_EVENT,
    COLLECTION_ON, // if we need to do this manually?
    COLLECTION_OFF, // if we need to do this manually?
    ALL_EVENTS_RECEIVED,
    DELETE_ALL_EVENTS,
    REQUEST_TRANSMIT,
    REQUEST_CURRENT_EVENTS,

    WIFI_CREDENTIALS,
    CELLULAR_MODULE,
    DISCONNECT,
    SENSOR_DATA,
    SET_TIME,
    GET_TIME,

    UNKNOWN
};

struct scheduleEvents {
    uint32_t start;
    uint32_t end;
    // uint8_t samplingCompartmentId
};

struct calibrationId {
    uint8_t motorId;
};


struct controllerEvent {
    SystemEvent type;

    union {
        uint32_t time;
        calibrationId id;
    };
};

/*struct scheduleParams {
    uint32_t scheduleId;
    size_t eventCount;
    scheduleEvents events[MAX_SCHEDULING_EVENTS_PER_BATCH];
};*/



// passing trivially copyable events from cloud to controller
/*struct systemCommand {
    SystemEvent type;

    union {
        scheduleParams schedule;
        calibrationParams calibration;
    };
};*/

struct wifiCredentials {
    char ssid[64];
    char pwd[64];
};

struct sensorData {
    float co2;
    int traffic;
    bool calibrated;
};


struct cloudEvent {
    SystemEvent type;

    union {
        wifiCredentials credentials;
        sensorData sensor;
        char buffer[64];
    };
};

// cleaner pin definitions for stepper motor opto fork pairs
typedef struct motorOptoForkPairConf {
    uint8_t motorPin1;
    uint8_t motorPin2;
    uint8_t motorPin3;
    uint8_t motorPin4;
    uint8_t optoForkPin;
} motorUnitConf;

enum class EntranceMode {
    PollenCollectionOff,
    PollenCollectionOn,
    Unknown
};

#endif //HUMBLE_BEE_PROJECT_SYSTEMTYPES_H

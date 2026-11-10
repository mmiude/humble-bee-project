//
// Created by Mmiud on 10/22/2026.
//

#ifndef HUMBLE_BEE_PROJECT_SYSTEMTYPES_H
#define HUMBLE_BEE_PROJECT_SYSTEMTYPES_H

#define MAX_SCHEDULING_EVENTS_PER_BATCH 28

#include <cstdint>

enum class CommandType {
    UPDATE_SCHEDULE,
    CALIBRATE_SYSTEM,
    RUN_NEXT_SCHEDULE_EVENT,
    COLLECTION_ON, // if we need to do this manually?
    COLLECTION_OFF, // if we need to do this manually?
    UNKNOWN
};

struct scheduleEvents {
    uint32_t start;
    uint32_t end;
    // uint8_t samplingCompartmentId
};

struct scheduleParams {
    uint32_t scheduleId;
    size_t eventCount;
    scheduleEvents events[MAX_SCHEDULING_EVENTS_PER_BATCH];
};

struct calibrationParams {
    uint8_t motorId;
};

// passing trivially copyable events from cloud to controller
struct systemCommand {
    CommandType type;

    union {
        scheduleParams schedule;
        calibrationParams calibration;
    };
};

struct cloudData {
    int id;
    char ssid[64];
    char pwd[64];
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

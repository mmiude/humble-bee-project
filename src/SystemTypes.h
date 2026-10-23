//
// Created by Mmiud on 10/22/2026.
//

#ifndef HUMBLE_BEE_PROJECT_SYSTEMTYPES_H
#define HUMBLE_BEE_PROJECT_SYSTEMTYPES_H

enum class SystemCommands : uint8_t {
    CollectionOn,
    CollectionOff,
    CalibrateEntranceDisk,
    CalibrateSamplingCompartment,
    CalibrateAll,
    SwitchCompartment,
    ResetCompartment
};

typedef struct motorOptoForkPairConf {
    uint8_t motorPin1;
    uint8_t motorPin2;
    uint8_t motorPin3;
    uint8_t motorPin4;
    uint8_t optoForkPin;
} motorUnitConf;

#endif //HUMBLE_BEE_PROJECT_SYSTEMTYPES_H

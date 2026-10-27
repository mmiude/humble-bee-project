//
// Created by Mmiud on 10/21/2026.
//

#ifndef HUMBLE_BEE_PROJECT_MOTORUNITCONTROLLER_H
#define HUMBLE_BEE_PROJECT_MOTORUNITCONTROLLER_H

#include <memory>
#include "MotorOptoForkPair.h"
#include "SystemTypes.h"

class MotorUnitController {
public:
    enum class EntranceMode {
        PollenCollectionOff,
        PollenCollectionOn,
        Unknown
    };

    MotorUnitController(motorUnitConf entrance, motorUnitConf sample, int compartmentCount, float degreeBetweenEntranceHoles = 108.0);
    ~MotorUnitController() = default;

    bool calibrateAll();
    bool calibrateEntranceDisk();
    bool calibrateSamplingCompartment();

    void setPollenCollectionOn(bool collectionOn);
    void switchSamplingCompartment();
    void resetSamplingCompartment();

private:
    MotorOptoForkPair entranceDisk;
    MotorOptoForkPair samplingCompartment;
    int samplingCompartmentCount;
    float entranceDiskWedgePortion;
    EntranceMode currentEntranceMode;
    int currentSamplingCompartment;
};


#endif //HUMBLE_BEE_PROJECT_MOTORUNITCONTROLLER_H

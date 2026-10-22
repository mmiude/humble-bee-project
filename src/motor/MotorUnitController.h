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
    MotorUnitController(std::unique_ptr<MotorOptoForkPair>entrance, std::unique_ptr<MotorOptoForkPair>sample, int compartmentCount, float wedgePortion);
    ~MotorUnitController() = default;

    bool calibrateAll();
    bool calibrateEntranceDisk();
    bool calibrateSamplingCompartment();

    void setEnteringMode(EntranceMode mode);
    void switchSamplingCompartment();
    void resetSamplingCompartment();

    enum class State {
        Idle,
        Calibrating,
        Rotating,
        Error
    };


private:
    std::unique_ptr<MotorOptoForkPair>entranceDisk;
    std::unique_ptr<MotorOptoForkPair>samplingCompartment;
    int samplingCompartmentCount;
    float entranceDiskWedgePortion;

    State currentState;
    EntranceMode currentEntranceMode;
    int currentSamplingCompartment;
};


#endif //HUMBLE_BEE_PROJECT_MOTORUNITCONTROLLER_H

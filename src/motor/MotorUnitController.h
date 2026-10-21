//
// Created by Mmiud on 10/21/2026.
//

#ifndef HUMBLE_BEE_PROJECT_MOTORUNITCONTROLLER_H
#define HUMBLE_BEE_PROJECT_MOTORUNITCONTROLLER_H

#include <memory>
#include "MotorOptoForkPair.h"

class MotorUnitController {
public:
    MotorUnitController(std::unique_ptr<MotorOptoForkPair>entrance, std::unique_ptr<MotorOptoForkPair>sample);
    ~MotorUnitController() = default;

    bool calibrateAll();
    bool calibrateEntranceDisk();
    bool calibrateSamplingCompartment();

    void setEnteringMode(int mode);
    void selectSamplingCompartment(int compartment);

private:
    std::unique_ptr<MotorOptoForkPair>EntranceDisk;
    std::unique_ptr<MotorOptoForkPair>SamplingCompartment;
};


#endif //HUMBLE_BEE_PROJECT_MOTORUNITCONTROLLER_H

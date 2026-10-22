//
// Created by Mmiud on 10/21/2026.
//

#include "MotorUnitController.h"

MotorUnitController::MotorUnitController(std::unique_ptr<MotorOptoForkPair>entrance, std::unique_ptr<MotorOptoForkPair>sample, const int compartmentCount, const float wedgePortion) :
entranceDisk(std::move(entrance)), samplingCompartment(std::move(sample)), samplingCompartmentCount(compartmentCount), entranceDiskWedgePortion(wedgePortion) {

    currentState = State::Idle;
    currentEntranceMode = EntranceMode::Unknown;
    currentSamplingCompartment = 0;
}

bool MotorUnitController::calibrateAll() {
    if (entranceDisk->calibrate() && samplingCompartment->calibrate()) {
        currentEntranceMode = EntranceMode::PollenCollectionOff;
        currentSamplingCompartment = 1;
        return true;
    }
    return false;
}

bool MotorUnitController::calibrateEntranceDisk() {
    if (entranceDisk->calibrate()) {
        currentEntranceMode = EntranceMode::PollenCollectionOff;
        return true;
    }
    return false;
}

bool MotorUnitController::calibrateSamplingCompartment() {
    if (samplingCompartment->calibrate()) {
        currentSamplingCompartment = 1;
        return true;
    }
    return false;
}

void MotorUnitController::setEnteringMode(const EntranceMode mode) {
    if (currentEntranceMode == EntranceMode::Unknown) std::cout << "Unknown entrance disk mode. Please calibrate first." << std::endl;

    else if (mode == EntranceMode::PollenCollectionOff && currentEntranceMode == EntranceMode::PollenCollectionOn) {
        const int stepsToMove = entranceDisk->getTotalStepCount() * entranceDiskWedgePortion;
        std::cout << "steps to move: " << stepsToMove << std::endl;
        entranceDisk->move(stepsToMove, false);
        currentEntranceMode = EntranceMode::PollenCollectionOff;
    }
    else if (mode == EntranceMode::PollenCollectionOn && currentEntranceMode == EntranceMode::PollenCollectionOff) {
        const int stepsToMove = entranceDisk->getTotalStepCount() * entranceDiskWedgePortion;
        std::cout << "steps to move: " << stepsToMove << std::endl;
        entranceDisk->move(stepsToMove, true);
        currentEntranceMode = EntranceMode::PollenCollectionOn;
    }
    else if (mode == currentEntranceMode) std::cout << "requested entrance mode is already active" << std::endl;

    else std::cout << "unknown entrance mode request..." << std::endl;
}

void MotorUnitController::switchSamplingCompartment(){
    if (currentSamplingCompartment == 0) std::cout << "Unknown sampling compartment. Please Calibrate first." << std::endl;

    else if (currentSamplingCompartment < samplingCompartmentCount) {
        const int stepsToMove = samplingCompartment->getTotalStepCount() / samplingCompartmentCount;
        samplingCompartment->move(stepsToMove, true);
        ++currentSamplingCompartment;
    }

    else {
        std::cout << "Sampling compartments full. Please empty compartments and reset" << std::endl;
    }
}

void MotorUnitController::resetSamplingCompartment() { // user must somehow confirm that the compartments are emptied and after this, this method is called.
    if (currentSamplingCompartment == 0) calibrateSamplingCompartment();

    else {
        const int compartmentsToMove = samplingCompartmentCount - currentSamplingCompartment + 1;
        const int stepsToMove = (samplingCompartment->getTotalStepCount() / samplingCompartmentCount) * compartmentsToMove;
        samplingCompartment->move(stepsToMove, true);
        currentSamplingCompartment = 1;
    }
}

//
// Created by Mmiud on 10/21/2026.
//

#include "MotorUnitController.h"

MotorUnitController::MotorUnitController(motorUnitConf entrance, motorUnitConf sample, const int compartmentCount, float degreeBetweenEntranceHoles) :
    entranceDisk(entrance.motorPin1, entrance.motorPin2, entrance.motorPin3, entrance.motorPin4, entrance.optoForkPin),
    samplingCompartment(sample.motorPin1, sample.motorPin2, sample.motorPin3, sample.motorPin4, sample.optoForkPin),
    samplingCompartmentCount(compartmentCount), entranceDiskWedgePortion(degreeBetweenEntranceHoles / 360.0f) {

    currentEntranceMode = EntranceMode::Unknown;
    currentSamplingCompartment = 0;

}

bool MotorUnitController::calibrateAll() {
    if (entranceDisk.calibrate() && samplingCompartment.calibrate()) {
        const int stepsToMove = entranceDisk.getTotalStepCount() * 0.22; // align the disk to be on top of free entrance hole
        entranceDisk.move(stepsToMove, true);
        currentEntranceMode = EntranceMode::PollenCollectionOff;
        currentSamplingCompartment = 1;
        return true;
    }
    return false;
}

bool MotorUnitController::calibrateEntranceDisk() {
    if (entranceDisk.calibrate()) {
        const int stepsToMove = entranceDisk.getTotalStepCount() * 0.22; // align the disk to be on top of free entrance hole
        entranceDisk.move(stepsToMove, true);
        currentEntranceMode = EntranceMode::PollenCollectionOff;
        return true;
    }
    return false;
}

bool MotorUnitController::calibrateSamplingCompartment() {
    if (samplingCompartment.calibrate()) {
        currentSamplingCompartment = 1;
        return true;
    }
    return false;
}

bool MotorUnitController::motorsCalibrated() const {
    return entranceDisk.isCalibrated();
}

void MotorUnitController::setPollenCollectionOn(const bool collectionOn) {
    if (currentEntranceMode == EntranceMode::Unknown) std::cout << "Unknown entrance disk mode. Please calibrate first." << std::endl;

    else if (!collectionOn && currentEntranceMode == EntranceMode::PollenCollectionOn) {
        const int stepsToMove = entranceDisk.getTotalStepCount() * entranceDiskWedgePortion;
        // std::cout << "steps to move: " << stepsToMove << std::endl;
        entranceDisk.move(stepsToMove, false);
        currentEntranceMode = EntranceMode::PollenCollectionOff;
    }
    else if (collectionOn && currentEntranceMode == EntranceMode::PollenCollectionOff) {
        const int stepsToMove = entranceDisk.getTotalStepCount() * entranceDiskWedgePortion;
        // std::cout << "steps to move: " << stepsToMove << std::endl;
        entranceDisk.move(stepsToMove, true);
        currentEntranceMode = EntranceMode::PollenCollectionOn;
    }
    else std::cout << "requested entrance mode is already active" << std::endl;
}

void MotorUnitController::switchSamplingCompartment(){
    if (currentSamplingCompartment == 0) std::cout << "Unknown sampling compartment. Please Calibrate first." << std::endl;

    else if (currentSamplingCompartment < samplingCompartmentCount) {
        const int stepsToMove = samplingCompartment.getTotalStepCount() / samplingCompartmentCount;
        samplingCompartment.move(stepsToMove, true);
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
        const int stepsToMove = (samplingCompartment.getTotalStepCount() / samplingCompartmentCount) * compartmentsToMove;
        samplingCompartment.move(stepsToMove, true);
        currentSamplingCompartment = 1;
    }
}

EntranceMode MotorUnitController::getEntranceMode() const {
    return currentEntranceMode;
}

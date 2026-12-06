//
// Created by Mmiud on 10/30/2026.
//

#ifndef HUMBLE_BEE_PROJECT_ISENSORS_H
#define HUMBLE_BEE_PROJECT_ISENSORS_H

class ISensors {
public:
    virtual ~ISensors() = default;

    virtual void calibrateSensor() = 0;
    virtual void initSensor() = 0;
    virtual float readMeasurementValue() = 0;

};

#endif //HUMBLE_BEE_PROJECT_ISENSORS_H

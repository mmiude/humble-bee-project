//
// Created by Mmiud on 10/30/2026.
//

#ifndef HUMBLE_BEE_PROJECT_SCD30_H
#define HUMBLE_BEE_PROJECT_SCD30_H

#include <memory>
#include <span>
#include "ISensors.h"
#include "PicoI2C.h"

class Scd30 : public ISensors {
public:
    Scd30(std::shared_ptr<PicoI2C> i2cBus, uint devAddress);

    bool initSensor() override;
    float readMeasurementValue() override;

private:
    std::shared_ptr<PicoI2C> i2c_bus;
    uint dev_addr;

    bool newDataAvailable();
    float decodeReading(std::span<const uint8_t, 6> data);
    bool dataVerified(std::span<const uint8_t> data);
    uint8_t crc(std::span<const uint8_t> bytes); 

};


#endif //HUMBLE_BEE_PROJECT_SCD30_H

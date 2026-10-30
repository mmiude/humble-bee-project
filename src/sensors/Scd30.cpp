//
// Created by Mmiud on 10/30/2026.
//

#include "Scd30.h"

Scd30::Scd30(std::shared_ptr<PicoI2C> i2cBus, const uint devAddress) : i2c_bus(i2cBus), dev_addr(devAddress) {

}

bool Scd30::initSensor() {

}

float Scd30::readMeasurementValue() {

}

bool Scd30::newDataAvailable() {

}

float Scd30::decodeReading(std::span<const uint8_t, 6> data) {

}

bool Scd30::dataVerified(std::span<const uint8_t> data) {

}

uint8_t Scd30::crc(std::span<const uint8_t> bytes) {

}



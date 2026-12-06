//
// Created by Mmiud on 10/30/2026.
//

#include "Scd30.h"

Scd30::Scd30(std::shared_ptr<PicoI2C> i2cBus, const uint devAddress) : i2c_bus(i2cBus), dev_addr(devAddress) {

}

void Scd30::calibrateSensor() {

    disableASC();
    // set measurement interval to 2s
    std::vector<uint8_t> command{0x46, 0x00};
    std::vector<uint8_t> params{0x00, 0x02};

    command.insert(command.end(), params.begin(), params.end());
    command.emplace_back(crc(params));

    i2c_bus->write(dev_addr, command.data(), command.size());
    vTaskDelay(pdMS_TO_TICKS(150));

    // take measurements at least 2min (3min loop just in case)
    TickType_t now_t = xTaskGetTickCount();
    while (xTaskGetTickCount() - now_t <= pdMS_TO_TICKS(180 * 1000)) {
        std::cout << "CO2: " << readMeasurementValue() << "\n";
        vTaskDelay(pdMS_TO_TICKS(2000));
    }
    setFRCMode();
}

void Scd30::initSensor() {
    if (isConnected()) {

        std::vector<uint8_t> command{0x00, 0x10};
        std::vector<uint8_t> params{0x00, 0x00};

        command.insert(command.end(), params.begin(), params.end());
        command.emplace_back(crc(params));

        i2c_bus->write(dev_addr, command.data(), command.size());
        vTaskDelay(pdMS_TO_TICKS(200));

        printf("Warming up CO2 sensor...\n");

        for (int i = 0; i < 15; ++i) {
            readMeasurementValue();
            vTaskDelay(pdMS_TO_TICKS(2000)); // first values are shit and we want to discard them...
        }
    }
    else std::cout << "SCD30 not connected" << std::endl;
}

float Scd30::readMeasurementValue() {
    float co2 = 0.0;
    if (newDataAvailable()) {
        constexpr uint8_t MEASUREMENT_RESPONSE_LENGTH = 18;

        std::vector<uint8_t> command{0x03, 0x00};
        std::vector<uint8_t> response(MEASUREMENT_RESPONSE_LENGTH);

        uint8_t retry = 3;
        bool verified = false;

        do {
            i2c_bus->write(dev_addr, command.data(), command.size());
            vTaskDelay(pdMS_TO_TICKS(10));
            i2c_bus->read(dev_addr, response.data(), response.size());

            verified = dataVerified(response);
        } while (!verified && --retry >  0);

        if (verified) {
            constexpr uint8_t DATA_LENGTH = 6;
            using dataRange = std::span<uint8_t, DATA_LENGTH>;
            uint8_t index = 0;

            co2 = decodeReading(dataRange{response.begin() + index++ * DATA_LENGTH, DATA_LENGTH});
            float temp = decodeReading(dataRange{response.begin() + index++ * DATA_LENGTH, DATA_LENGTH});
            float hum = decodeReading(dataRange{response.begin() + index++ * DATA_LENGTH, DATA_LENGTH});

            //std::cout << "co2: " << co2 << std::endl;
            //std::cout << "temp: " << temp << std::endl;
            //std::cout << "humidity: " << hum << std::endl;
        }
        else std::cout << "failed to read measurement data" << std::endl;
    }
    return co2;
}

bool Scd30::newDataAvailable() const {

    std::vector<uint8_t> command{0x02, 0x02};
    std::vector<uint8_t> response(3);

    i2c_bus->write(dev_addr, command.data(), command.size());
    vTaskDelay(pdMS_TO_TICKS(10));
    i2c_bus->read(dev_addr, response.data(), response.size());

    uint16_t response_int = (static_cast<uint16_t>(response.at(0)) << 8) | response.at(1);
    //std::cout << "new data available response: " << std::hex << response_int << std::endl;

    if (crc(response) == 0) {
        return response.at(1) == 0x01;
    }

    std::cout << "crc check failed at new data available" << std::endl;
    return false;
}

float Scd30::decodeReading(std::span<const uint8_t, 6> data) {
    return std::bit_cast<float>(data[0] << 24 | data[1] << 16 | data[3] << 8 | data[4]);
}

bool Scd30::dataVerified(std::span<const uint8_t> data) {
    bool verified = true;

    for (uint8_t i = 0; i < data.size() / 3 && verified; ++i)
    {
        verified = crc(data.subspan(i * 3, 3)) == 0; // pass three bytes to crc check 2 data bytes + 1 crc byte
    }

    return verified;
}

uint8_t Scd30::crc(std::span<const uint8_t> bytes) {
    uint8_t crc = 0xFF;
    for (auto byte : bytes)
    {
        crc ^= byte;
        for (uint8_t bit = 8; bit > 0; --bit)
        {
            if (crc & 0x80) { crc = (crc << 1) ^ 0x31u; }
            else
            {
                crc = (crc << 1);
            }
        }
    }
    return crc;
}

bool Scd30::isConnected() {
    std::vector<uint8_t> command{0xD1, 0x00};
    std::vector<uint8_t> response(3);

    i2c_bus->write(dev_addr, command.data(), command.size());
    i2c_bus->read(dev_addr, response.data(), response.size());

    if (crc(response) == 0) {
        uint16_t version = (static_cast<uint16_t>(response.at(0)) << 8) | response.at(1);
        //std::cout << "firmware version: " << std::hex << version << std::endl;
        return true;
    }
    return false;
}

void Scd30::disableASC() {
    std::vector<uint8_t> command{0x53, 0x06};
    std::vector<uint8_t> response(3);

    i2c_bus->write(dev_addr, command.data(), command.size());
    vTaskDelay(pdMS_TO_TICKS(10));
    i2c_bus->read(dev_addr, response.data(), response.size());

    if (crc(response) == 0) {
        if (response.at(1) != 0) {
            std::cout << "setting ASC mode off" << std::endl;
            command = {0x53, 0x06};
            std::vector<uint8_t> params{0x00, 0x00};
            command.insert(command.end(), params.begin(), params.end());
            command.emplace_back(crc(params));
            i2c_bus->write(dev_addr, command.data(), command.size());
            vTaskDelay(pdMS_TO_TICKS(150));
        }
        else std::cout << "ASC mode disabled" << std::endl;
    }
    else std::cout << "CRC check failed with ASC check" << std::endl;
}

void Scd30::setFRCMode() { // this command should be send after sensor has been running on continuous measurement mode with 2s interval at least 2 min in around ~450 ppm environment

    printf("Setting FRC mode on.\n");

    std::vector<uint8_t> command{0x52, 0x04};
    std::vector<uint8_t> params{0x01, 0xA4}; // target baseline 420 ppm

    command.insert(command.end(), params.begin(), params.end());
    command.emplace_back(crc(params));

    i2c_bus->write(dev_addr, command.data(), command.size());
    vTaskDelay(pdMS_TO_TICKS(150));
}


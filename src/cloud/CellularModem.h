//
// Created by Mmiud on 11/2/2026.
//

#ifndef HUMBLE_BEE_PROJECT_CELLULARMODEM_H
#define HUMBLE_BEE_PROJECT_CELLULARMODEM_H

#include "PicoOsUart.h"
#include <vector>
#include <iostream>

// TODO: this inherits ITransport interface and implements functions accordingly
class CellularModem {
public:
    CellularModem(int uart_nr, int tx_pin, int rx_pin, int speed, int stop = 1, int tx_size = 256, int rx_size = 256);

    void sendAtCommand(const std::string &command);
    void checkAtResponse(const std::string &command);

private:
    PicoOsUart uart;

    std::string_view parseResponse(std::string_view line, std::string_view command);
};


#endif //HUMBLE_BEE_PROJECT_CELLULARMODEM_H

//
// Created by Mmiud on 11/2/2026.
//

#ifndef HUMBLE_BEE_PROJECT_CELLULARMODEM_H
#define HUMBLE_BEE_PROJECT_CELLULARMODEM_H

#include "PicoOsUart.h"
#include <vector>
#include <iostream>

class CellularModem {
public:
    CellularModem(int uart_nr, int tx_pin, int rx_pin, int speed);

    void sendAtCommand(const std::string &command);
    void checkAtResponse();

private:
    PicoOsUart uart;
};


#endif //HUMBLE_BEE_PROJECT_CELLULARMODEM_H

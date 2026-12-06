//
// Created by Mmiud on 11/2/2026.
//

#ifndef HUMBLE_BEE_PROJECT_CELLULARMODEM_H
#define HUMBLE_BEE_PROJECT_CELLULARMODEM_H

#include "PicoOsUart.h"
#include <vector>
#include <iostream>
#include "ITransport.h"
#include "GPIOPin.h"
#include "PicoClock.h"

class CellularModem : public ITransport {
public:
    CellularModem(int uart_nr, int tx_pin, int rx_pin, int speed, int stop = 1, int tx_size = 256, int rx_size = 256);

    int connectNetwork() override;
    int disconnectNetwork() override;
    int connectSocket(const char *hostname, int port) override;
    int disconnectSocket() override;
    int read(unsigned char *buffer, int len, int timeout) override;
    int write(unsigned char *buffer, int len, int timeout) override;
    int syncTime() override;

private:
    PicoOsUart uart;

    bool sendAtCommand(const std::string& cmd, const std::string &expected, uint32_t timeout_ms);
    bool checkNetworkRegistration();
    bool exitTransparentMode();
    bool isSocketOpen();
};


#endif //HUMBLE_BEE_PROJECT_CELLULARMODEM_H

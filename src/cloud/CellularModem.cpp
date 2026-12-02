//
// Created by Mmiud on 11/2/2026.
//

#include "CellularModem.h"
#include <cstring>

CellularModem::CellularModem(int uart_nr, int tx_pin, int rx_pin, int speed, int stop, int tx_size, int rx_size) : uart(uart_nr, tx_pin, rx_pin, speed, stop, tx_size, rx_size) {

}

int CellularModem::connectNetwork() {
    if (!sendAtCommand("AT", "OK", 500)) return -1;
    if (!sendAtCommand("ATE0", "OK", 500)) return -1;

    if (sendAtCommand ("AT+CPIN?", "+CPIN: SIM PIN", 500)) { // check if sim card needs pin code
        if (!sendAtCommand("AT+CPIN=\"1234\"", "OK", 2000)) return -1;
    }

    if (!sendAtCommand("AT+CTZU=1", "OK", 9000)) return -1; // enable automatic time and time zone update via NITZ -> this is needed that AT+CCLK returns current time
    if (!checkNetworkRegistration()) return -1;
    if (!sendAtCommand(R"(AT+CGDCONT=1,"IP","internet")", "OK", 2000)) return -1; // set access point name and packet data protocol

    if (!sendAtCommand("AT+CSSLCFG=\"sslversion\", 0,3", "OK", 3000)) return -1;
    if (!sendAtCommand("AT+CSSLCFG=\"authmode\",0,0", "OK", 3000)) return -1;
    if (!sendAtCommand("AT+CCHMODE=1", "OK", 1000)) return -1; // transparent mode with tls connection

    if (!sendAtCommand("AT+CGACT=1,1", "OK", 5000)) return -1; // to make sure IP address is assigned
    //if (!sendAtCommand("AT+CCHSTART", "OK", 5000)) return -1; // start ssl service
    return sendAtCommand("AT+CCHSTART", "OK", 5000) ? 0 : -1; // start ssl service
}

int CellularModem::disconnectNetwork() {
    if (!sendAtCommand("AT+CCHSTOP", "OK", 5000)) return -1; // stop ssl service
    return sendAtCommand("AT+CPOF", "OK", 2000) ? 0 : -1;
}

int CellularModem::connectSocket(const char *hostname, int port) {
    if (!sendAtCommand("AT+CCHSSLCFG=0,0", "OK", 9000)) return -1;
    char cmd[128];
    snprintf(cmd, sizeof(cmd), R"(AT+CCHOPEN=0,"%s",%d,2)", hostname, port); // connect to ssl server -> open tcp socket
    return sendAtCommand(cmd,"CONNECT" ,15000) ? 0 : -1;
}

int CellularModem::disconnectSocket() {
    if (!sendAtCommand("AT", "OK", 500)) {
        for (int i = 0; i < 5; i++) {
            if (exitTransparentMode()) return sendAtCommand("AT+CCHCLOSE=0", "OK", 5000) ? 0 : -1;
        }
    }
    // if (isSocketOpen()) return sendAtCommand("AT+CCHCLOSE=0", "OK", 5000) ? 0 : -1; let's think about this later on...
    return 0;
}

int CellularModem::read(unsigned char *buffer, int len, int timeout) {
    return uart.read(buffer, len, pdMS_TO_TICKS(timeout));
}

int CellularModem::write(unsigned char *buffer, int len, int timeout) {
    return uart.write(buffer, len, pdMS_TO_TICKS(timeout));
}

bool CellularModem::sendAtCommand(const std::string& cmd, const std::string &expected, uint32_t timeout_ms) {

    uart.flush();
    uart.send(cmd + "\r\n");

    uint8_t buffer[248];
    int bytes = 0;

    while ((bytes = uart.read(buffer, sizeof(buffer) - 1, timeout_ms))) {
        std::string response(buffer, buffer + bytes);
        printf("Response: %s for command: %s\n", response.c_str(), cmd.c_str());
        if (response.find(expected) != std::string::npos) return true;
        if (response.find("ERROR") != std::string::npos) return false;
    }
    printf("here\n");

    return false;
}

bool CellularModem::checkNetworkRegistration() {
    uint8_t buffer[248];
    int n = 0; int stat = 0;

    for (int i = 0; i < 10; i++) { // wait until cellular module has successfully registered on network poll every one second.
        uart.flush();
        uart.send("AT+CEREG?\r\n");

        if (int bytes = uart.read(buffer, sizeof(buffer) -1, 1000); bytes > 0) {
            std::string response(buffer, buffer + bytes);
            if (response.find("OK") != std::string::npos) {
                //printf("reg response: %s\n", response.c_str());
                if (auto sub_str = strstr(response.c_str(), "+CEREG:"); sub_str != nullptr) {
                    if (sscanf(sub_str, "+CEREG: %d,%d", &n, &stat) == 2);
                    if (stat == 1 || stat == 5) return true;
                }
            }
        }
        vTaskDelay(pdMS_TO_TICKS(1000));
    }
    return false;
}

int CellularModem::syncTime() {

    uart.flush();
    uart.send("AT+CCLK?\r\n");
    uint8_t buffer[248];
    int bytes = 0;

    while ((bytes = uart.read(buffer, sizeof(buffer) - 1, 9000))) {
        std::string response(buffer, buffer + bytes);
        std::string expected = "+CCLK: ";

        if (response.find("OK")) {
            if (auto pos = response.find(expected); pos != std::string::npos) {
                auto start_pos = pos + expected.size();
                if (response.at(start_pos) == '"') ++start_pos;
                auto end_pos = response.find_last_of('"');
                PicoClock::init();
                return PicoClock::setUtcInts(response.substr(start_pos, (end_pos - start_pos))) ? 0 : -1;
            }
        }
        if (response.find("ERROR")) return -1;
    }
    return -1;
}

bool CellularModem::exitTransparentMode() {
    uart.flush();
    vTaskDelay(pdMS_TO_TICKS(1000));
    uart.send("+++"); // sequence needed to end transparent mode
    vTaskDelay(pdMS_TO_TICKS(1000));

    uint8_t buffer[124];
    int bytes = 0;

    while ((bytes = uart.read(buffer, sizeof(buffer) - 1, 1000))) {
        std::string response(buffer, buffer + bytes);
        printf("Response: %s for command: %s\n", response.c_str(), "+++");
        if (response.find("OK") != std::string::npos) return true;
        if (response.find("ERROR") != std::string::npos) return false;
    }
    return false;
}

bool CellularModem::isSocketOpen() {
    uart.flush();

    uint8_t buffer[248];
    int bytes = 0;

    while ((bytes = uart.read(buffer, sizeof(buffer) - 1, 12000))) {
        std::string response(buffer, buffer + bytes);
        printf("Response: %s for is socket open request.\n", response.c_str());
        return response.find("+CCHOPEN: 0,") != std::string::npos && response.find("+CCHOPEN: 0,\"\"") == std::string::npos;
    }
    return false;
}


//
// Created by Mmiud on 11/2/2026.
//

#include "CellularModem.h"

CellularModem::CellularModem(int uart_nr, int tx_pin, int rx_pin, int speed, int stop, int tx_size, int rx_size) : uart(uart_nr, tx_pin, rx_pin, speed, stop, tx_size, rx_size) {

}

int CellularModem::connectNetwork() {
    if (!sendAtCommand("AT", "OK", 500)) return -1;
    if (!sendAtCommand("ATE0", "OK", 500)) return -1;

    if (sendAtCommand ("AT+CPIN?", "+CPIN: SIM PIN", 500)) {
        printf("sending pin\n");
        if (!sendAtCommand("AT+CPIN=\"1234\"", "OK", 2000)) {
            printf("failed sending pin\n");
            return -1;
        }
    } else printf("skipping pin\n");

    sendAtCommand("AT+CTZU=1", "OK", 9000); // enable automatic time and time zone update via NITZ -> this is needed that AT+CCLK returns current time

    vTaskDelay(15000);
    sendAtCommand("AT+CEREG?", "+CEREG: 0,1", 1000);
    sendAtCommand("AT+CEREG?", "+CEREG: 0,5", 1000);

    if (!sendAtCommand("AT+CGDCONT=1,\"IP\",\"internet\"", "OK", 2000)) return -1;

    //if (!sendAtCommand("AT+CIPRXGET=1", "OK", 2000)) return -1;

    if (!sendAtCommand("AT+CIPMODE=1", "OK", 1000)) return -1;  // should we use transparent mode? -> let's try... -> paho works with this but sntp does not....

    return sendAtCommand("AT+NETOPEN", "+NETOPEN: 0", 10000) ? 0 : -1;
}

int CellularModem::disconnectNetwork() {
    sendAtCommand("AT+NETCLOSE", "+NETCLOSE: 0", 5000);
    vTaskDelay(3000);
    sendAtCommand("AT+CPOF", "OK", 2000);
    return 0;
}

int CellularModem::connectSocket(const char *hostname, int port) {
    char cmd[128];
    snprintf(cmd, sizeof(cmd), "AT+CIPOPEN=0,\"TCP\",\"%s\",%d", hostname, port);

    //return sendAtCommand(cmd, "+CIPOPEN: 0,0", 15000) ? 0 : -1;
    return sendAtCommand(cmd, "CONNECT", 15000) ? 0 : -1;
}

int CellularModem::disconnectSocket() {
    if (sendAtCommand("AT+CIPMODE?", "AT+CIPMODE=1", 5000)) {
        vTaskDelay(pdMS_TO_TICKS(1000));
        uart.send("+++");
        vTaskDelay(pdMS_TO_TICKS(1000));
    }
    if (sendAtCommand("AT+CIPCLOSE?", "+CIPCLOSE:1", 5000)) {
        return sendAtCommand("AT+CIPCLOSE=0", "+CIPCLOSE: 0,0", 5000) ? 0 : -1;
    }
    return 0;
}

int CellularModem::read(unsigned char *buffer, int len, int timeout) {
    /*std::vector<uint8_t> temp_buf(len);
    int rc = uart.read(temp_buf.data(), len, timeout);
    std::string response(temp_buf.begin(), temp_buf.end());
    printf("read method response: %s\n", response.c_str());
    size_t pos = response.find("+CIPRXGET: 2,0");

    *buffer = static_cast<unsigned char>(response);*/
    // we need to strip down the extra shit from the response that the modem sends before sending forward to mqtt paho
    return uart.read(buffer, len, pdMS_TO_TICKS(timeout));
}

int CellularModem::write(unsigned char *buffer, int len, int timeout) {
    /*char cmd[128];
    snprintf(cmd, sizeof(cmd), "AT+CIPSEND=0,%d", len);
    if (!sendAtCommand(cmd, ">", 1000)) return -1;
    uart.write(buffer, len);

    std::vector<uint8_t> rawResponse(128);
    uart.read(rawResponse.data(), rawResponse.size(), pdMS_TO_TICKS(20000));
    std::string response(rawResponse.begin(), rawResponse.end());

    int link = -1, reqLen = 0, cnfLen = 0;
    if (size_t pos = response.find("+CIPSEND:") ; pos != std::string::npos) {
        if (sscanf(response.c_str() + pos, "+CIPSEND: %d,%d,%d", &link, &reqLen, &cnfLen) == 3) {
            if (link == 0) return cnfLen;
        }
    }*/
    return uart.write(buffer, len, pdMS_TO_TICKS(timeout));
}

bool CellularModem::sendAtCommand(const std::string& cmd, const std::string &expected, uint32_t timeout_ms) {

    uart.flush(); // flush any left over shit from the buffer
    uart.send(cmd + "\r\n"); // send command

    uint8_t buffer[248];
    int bytes = uart.read(buffer, sizeof(buffer), timeout_ms);

    std::string response(buffer, buffer + bytes);

    printf("Response: %s for command: %s\n", response.c_str(), cmd.c_str());

    return true;
}

int CellularModem::syncTime() {

    uart.flush();
    uart.send("AT+CCLK?\r\n");
    uint8_t buffer[248];

    int bytes = uart.read(buffer, sizeof(buffer), 9000);
    std::string response(buffer, buffer + bytes);
    printf("Response: %s for time\n", response.c_str());
    std::string expected = "+CCLK: ";

    if (response.find("OK")) {
        auto pos = response.find(expected);
        auto start_pos = pos + expected.size();
        if (response.at(start_pos) == '"') ++start_pos;
        auto end_pos = response.find_last_of('"');
        PicoClock::init();
        return PicoClock::setUtcString(response.substr(start_pos, (end_pos - start_pos)));
    }
    return 0;
}


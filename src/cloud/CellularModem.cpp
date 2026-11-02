//
// Created by Mmiud on 11/2/2026.
//

#include "CellularModem.h"

CellularModem::CellularModem(int uart_nr, int tx_pin, int rx_pin, int speed) : uart(uart_nr, tx_pin, rx_pin, speed) {

}

void CellularModem::sendAtCommand(const std::string &command) {
    uart.send(command + "\r\n");
}

void CellularModem::checkAtResponse() {
    std::vector<uint8_t> rawResponse(256);
    uart.read(rawResponse.data(), rawResponse.size(), pdMS_TO_TICKS(100));
    std::string response(rawResponse.begin(), rawResponse.end());

    std::cout << "Response: " << response << std::endl;
}
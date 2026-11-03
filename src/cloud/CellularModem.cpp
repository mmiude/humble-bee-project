//
// Created by Mmiud on 11/2/2026.
//

#include "CellularModem.h"

CellularModem::CellularModem(int uart_nr, int tx_pin, int rx_pin, int speed, int stop, int tx_size, int rx_size) : uart(uart_nr, tx_pin, rx_pin, speed, stop, tx_size, rx_size) {

}

void CellularModem::sendAtCommand(const std::string &command) {
    uart.send(command + "\r\n");
    checkAtResponse(command);

}

void CellularModem::checkAtResponse(const std::string &command) {
    std::vector<uint8_t> rawResponse(256);
    uart.read(rawResponse.data(), rawResponse.size(), pdMS_TO_TICKS(50));
    std::string response(rawResponse.begin(), rawResponse.end());

    if (response.find('OK') != std::string::npos) {
        std::cout << "Response OK" << std::endl;
        std::string_view parsedResponseView = parseResponse(response, command);
        if (!parsedResponseView.empty()) {
            std::string parsedResponse{parsedResponseView};
            std::cout << "Parsed response: " << parsedResponse << std::endl;
        }
    }
    else std::cout << "Response not okay!" << std::endl;

    std::cout << "******** complete response: *********" << std::endl;
    std::cout << "Response: " << response << std::endl;
}

std::string_view CellularModem::parseResponse(std::string_view line, std::string_view command) {
    auto keyPos = line.find(command);

    if (keyPos == std::string_view::npos) return {};
    std::cout << "found command from response" << std::endl;

    auto valueStartPos = line.find_first_of('\n') + 1;
    auto valueEndPos = line.find_first_of('\n', valueStartPos);

    if (valueEndPos == std::string_view::npos) return {};
    std::cout << "found new line from response" << std::endl;

    return line.substr(valueStartPos, (valueEndPos - valueStartPos));
}
//
// Created by Mmiud on 11/12/2026.
//

#include "IPStackPaho.h"


IPStackPaho::IPStackPaho(std::shared_ptr<ITransport> transport) : transporter(transport) {

}

void IPStackPaho::setTransport(std::shared_ptr<ITransport> transport) {
    transporter = transport;
}

int IPStackPaho::connect(const char *host, int port) {
    return transporter ? transporter->connect(host, port) : -1;
}

int IPStackPaho::read(unsigned char *buffer, int len, int timeout_ms) {
    return transporter ? transporter->read(buffer, len, timeout_ms) : -1;
}

int IPStackPaho::write(unsigned char *buffer, int len, int timeout_ms) {
    return transporter ? transporter->write(buffer, len, timeout_ms) : -1;
}

int IPStackPaho::disconnect() {
    return transporter ? transporter->disconnect() : -1;
}
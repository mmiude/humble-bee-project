//
// Created by Mmiud on 11/12/2026.
//

#ifndef HUMBLE_BEE_PROJECT_IPSTACKPAHO_H
#define HUMBLE_BEE_PROJECT_IPSTACKPAHO_H

#include <memory>
#include "ITransport.h"

class IPStackPaho {
public:
    IPStackPaho() : transporter(nullptr) {}
    explicit IPStackPaho(std::shared_ptr<ITransport> transport);

    void setTransport(std::shared_ptr<ITransport> transport);
    int connect(const char *host, int port);
    int read(unsigned char *buffer, int len, int timeout_ms);
    int write(unsigned char *buffer, int len, int timeout_ms);
    int disconnect();
    int connectNetwork();
    int disconnectNetwork();
    int syncTime();

private:
    std::shared_ptr<ITransport> transporter;
};


#endif //HUMBLE_BEE_PROJECT_IPSTACKPAHO_H

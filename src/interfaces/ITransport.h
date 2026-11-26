//
// Created by Mmiud on 11/12/2026.
//

#ifndef HUMBLE_BEE_PROJECT_ITRANSPORT_H
#define HUMBLE_BEE_PROJECT_ITRANSPORT_H

class ITransport {
public:
    virtual ~ITransport() = default;
    virtual int connectNetwork() = 0;
    virtual int disconnectNetwork() = 0;
    virtual int connectSocket(const char *host, int port) = 0;
    virtual int disconnectSocket() = 0;
    virtual int read(unsigned char *buffer, int len, int timeout_ms) = 0;
    virtual int write(unsigned char *buffer, int len, int timeout_ms) = 0;
    virtual int syncTime() = 0;
};

#endif //HUMBLE_BEE_PROJECT_ITRANSPORT_H

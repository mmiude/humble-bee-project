//
// Created by Mmiud on 11/12/2026.
//

#ifndef HUMBLE_BEE_PROJECT_WIFI_H
#define HUMBLE_BEE_PROJECT_WIFI_H

#include <cstdint>
#include <memory>
#include "ITransport.h"
#include "pico/stdlib.h"
#include "pico/cyw43_arch.h"

#include "lwip/pbuf.h"
#include "lwip/tcp.h"

class WiFi : public ITransport {
public:
    WiFi(const std::string &ssid_, const std::string &pwd_);
    int connectNetwork() override;
    int disconnectNetwork() override;
    int connectSocket(const char *hostname, int port) override;
    int disconnectSocket() override;
    int connect(uint32_t hostname, int port);
    int read(unsigned char *buffer, int len, int timeout) override;
    int write(unsigned char *buffer, int len, int timeout) override;
    int syncTime() override;

    // lwip callback functions
    static err_t tcp_client_sent(void *arg, struct tcp_pcb *tpcb, u16_t len);
    static err_t tcp_client_poll(void *arg, struct tcp_pcb *tpcb) ;
    static void tcp_client_err(void *arg, err_t err);
    static err_t tcp_client_recv(void *arg, struct tcp_pcb *tpcb, struct pbuf *p, err_t err);
    static err_t tcp_client_connected(void *arg, struct tcp_pcb *tpcb, err_t err);

    static const int BUF_SIZE{2048};
    static const int POLL_TIME_S{5};
private:
    std::string ssid;
    std::string pwd;
    struct tcp_pcb *tcp_pcb;
    ip_addr_t remote_addr;
    uint8_t buffer[BUF_SIZE];
    uint16_t count;
    uint32_t dropped;
    uint16_t wr; // write index
    uint16_t rd; // read index
    bool connected;
};


#endif //HUMBLE_BEE_PROJECT_WIFI_H

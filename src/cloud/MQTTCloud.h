//
// Created by Mmiud on 11/12/2026.
//

#ifndef HUMBLE_BEE_PROJECT_MQTTCLOUD_H
#define HUMBLE_BEE_PROJECT_MQTTCLOUD_H

#include <cstring>
#include <string>
#include "IPstackPaho.h"
#include "Countdown.h"
#include "MQTTClient.h"
#include "FreeRTOS.h"
#include "queue.h"
#include "task.h"

class MQTTCloud {
public:
    MQTTCloud(QueueHandle_t controller_queue, QueueHandle_t cloud_queue, const std::string &topic_sub, const std::string topic_pub, const std::string &ipaddress_, int port_);
    ~MQTTCloud() = default;
private:
    static void task_runner(void *params);
    void run();

    static MQTTCloud *instance;
    TaskHandle_t task_handle;
    QueueHandle_t cloud_q;
    QueueHandle_t controller_q;

    IPStackPaho IP_stack;
    std::string topic_s;
    std::string topic_p;
    std::string ip_addr;
    //const char *topic;
    //const char *ip_addr;
    int port;
    MQTT::Client<IPStackPaho, Countdown, 1024> client;
    std::string receivedMsg;

    void connect();
    void publish(char *buf);
    static void messageCallback(MQTT::MessageData &md);
    void handleIncomingMessage(const char *msg);
    void syncPicoClock();

};

#endif //HUMBLE_BEE_PROJECT_MQTTCLOUD_H

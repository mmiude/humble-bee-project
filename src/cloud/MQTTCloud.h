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
#include <vector>

class MQTTCloud {
public:
    MQTTCloud(QueueHandle_t controller_queue, QueueHandle_t cloud_queue, const std::string &ipaddress_, int port_);
    ~MQTTCloud() = default;
private:
    static void task_runner(void *params);
    void run();

    static MQTTCloud *instance;
    TaskHandle_t task_handle;
    QueueHandle_t cloud_q;
    QueueHandle_t controller_q;

    IPStackPaho IP_stack;
    std::string ip_addr;
    int port;
    MQTT::Client<IPStackPaho, Countdown, 1024> client;
    std::vector<std::string> sub_topics;
    std::vector<std::string> pub_topics;

    bool latestScheduleReceived;
    bool latestIntervalReceived;
    bool latestCommandsReceived;

    bool connect();
    bool init();
    void publish(const char *buf, const char *topic);
    static void messageCallback(MQTT::MessageData &md);
    void handleIncomingSchedulingEvents(const std::string &msg);
    void handleIncomingCommandEvent(const std::string &msg);
    void handleIncomingIntervalEvent(const std::string &msg);


};

#endif //HUMBLE_BEE_PROJECT_MQTTCLOUD_H

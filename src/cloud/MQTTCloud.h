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

#include "event_groups.h"

class MQTTCloud {
public:
    MQTTCloud(EventGroupHandle_t event_g, QueueHandle_t controller_queue, QueueHandle_t cloud_queue, const std::string &ipaddress_, int port_);
    ~MQTTCloud() = default;

    static constexpr uint32_t RECEIVED_SCHEDULE_BIT = (1 << 0);
    static constexpr uint32_t RECEIVED_INTERVAL_BIT = (1 << 1);
    static constexpr uint32_t RECEIVED_COMMAND_BIT = (1 << 2);

private:
    static void task_runner(void *params);
    void run();

    static MQTTCloud *instance;
    TaskHandle_t task_handle;
    EventGroupHandle_t event_group;
    QueueHandle_t cloud_q;
    QueueHandle_t controller_q;

    IPStackPaho IP_stack;
    std::string ip_addr;
    int port;
    MQTT::Client<IPStackPaho, Countdown, 1024> client;
    std::vector<std::string> sub_topics;
    std::vector<std::string> pub_topics;

    bool latestScheduleReceived; // not in use anymore?
    bool latestIntervalReceived; // not in use anymore?
    bool latestCommandsReceived; // not in use anymore?

    bool connect();
    bool init();
    void publish(const char *buf, const char *topic);
    static void messageCallback(MQTT::MessageData &md);
    void handleIncomingSchedulingEvents(const std::string &msg);
    void handleIncomingCommandEvent(const std::string &msg);
    void handleIncomingIntervalEvent(const std::string &msg);


};

#endif //HUMBLE_BEE_PROJECT_MQTTCLOUD_H

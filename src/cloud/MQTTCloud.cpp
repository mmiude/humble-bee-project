//
// Created by Mmiud on 11/12/2026.
//

#include "MQTTCloud.h"
#include "SystemTypes.h"
#include "ITransport.h"
#include "WiFi.h"
#include "CellularModem.h"
#include "SntpHelper.h"
#include "JsonHandler.h"

MQTTCloud * MQTTCloud::instance = nullptr;

MQTTCloud::MQTTCloud(QueueHandle_t controller_queue, QueueHandle_t cloud_queue, const std::string &ipaddress_, int port_) : controller_q(controller_queue), cloud_q(cloud_queue), ip_addr(ipaddress_), port(port_),
client(MQTT::Client<IPStackPaho, Countdown, 1024>(IP_stack)) {
    instance = this;
    receivedMsg = {};
    sub_topics = {"humbleBee/schedule", "humbleBee/command", "humbleBee/config/reporting"};
    pub_topics = {"humbleBee/co2", "humbleBee/bees", "humbleBee/ack"};
    xTaskCreate(MQTTCloud::task_runner, "MQTT_CLOUD", 256 * 8, this, tskIDLE_PRIORITY + 2, &task_handle);
}

void MQTTCloud::task_runner(void *params) {
    auto ins = static_cast<MQTTCloud *>(params);
    ins->run();
}

void MQTTCloud::run() {

    cloudEvent data{};
    xQueueReceive(cloud_q, &data, portMAX_DELAY);
    // first set the transport method: wifi / 4G module -> atm only wifi available
    if (data.type == SystemEvent::WIFI_CREDENTIALS) { // Wi-Fi does not work if domain name is passed instead of ip address atm
        std::shared_ptr<ITransport> transport = std::make_shared<WiFi>(data.credentials.ssid, data.credentials.pwd);
        IP_stack.setTransport(transport);
    }

    if (data.type == SystemEvent::CELLULAR_MODULE) {
        std::shared_ptr<ITransport> transport = std::make_shared<CellularModem>(1, 4, 5, 115200);
        IP_stack.setTransport(transport);
    }
    // connect network, sync pico clock and connect MQTT broker
    if (int rc = IP_stack.connectNetwork(); rc == 0) {
        printf("synch pico's RTC clock\n");
        IP_stack.syncTime();
        printf("trying to connect MQTT broker\n");
        if (!connect()) {
            printf("[ERROR]: Unable to connect to MQTT broker.\n");
            IP_stack.disconnect();
            IP_stack.disconnectNetwork();
        }
    }

    // once scheduling events have been read -> disconnect mqtt, socket and network connection

    while (true) {
        if (xQueueReceive(cloud_q, &data, pdMS_TO_TICKS(200)) == pdTRUE) { // we could block here with portMAX_DELAY until next wake up event is received
            // once waken up -> send sensor data to cloud -> read scheduling events -> once confirmed -> back to sleep
            if (data.type == SystemEvent::GET_TIME) {
                char test[] = "OK";
                publish(test, pub_topics[2].data());
            }
            if (data.type == SystemEvent::DISCONNECT) {
                if (int rc = IP_stack.disconnect(); rc == 0) {
                    if (rc = IP_stack.disconnectNetwork(); rc == 0) printf("successfully disconnected tcp socket and network.\n");
                }
                else printf("error while disconnecting :(\n");
            }
        }
        client.yield(2); // we call this inside a small loop and stop once scheduling events have been received
    }
}

bool MQTTCloud::connect() {

    int rc = IP_stack.connect(ip_addr.c_str(), port);;
    for (int i = 0; rc != 0 && i < 3; i++) { // we try tcp connection five times
        rc = IP_stack.connect(ip_addr.c_str(), port);
        printf("rc from TCP connect is %d\n", rc);
    }
    if (rc == -1) return false;

    printf("MQTT connecting\n");
    MQTTPacket_connectData data = MQTTPacket_connectData_initializer;
    data.MQTTVersion = 4;
    data.clientID.cstring = (char *) "miia123";
    rc = client.connect(data);

    for (int i = 0; i < 3 && rc != 0; i++) {
        printf("rc from MQTT connect is %d\n", rc);
        rc = client.connect(data);
    }

    if (rc == 0) {
        printf("MQTT connected\n");
        for (auto &t : sub_topics) {
            rc = client.subscribe(t.c_str(), MQTT::QOS0, messageCallback);
            if (rc != 0) return false;
            printf("MQTT subscribed to topic: %s\n", t.c_str());
            vTaskDelay(pdMS_TO_TICKS(20));
        }
        return true;
    }
    printf("failed to connect MQTT rc: %d\n", rc);
    return false;
}

void MQTTCloud::publish(char *buf, char *topic) {
    int rc = 0;
    if (!client.isConnected()) {
        printf("not connected\n");
        connect();
    }
    MQTT::Message message{};
    message.retained = false;
    message.dup = false;
    message.payload = buf;
    message.payloadlen = strlen(buf);
    message.qos = MQTT::QOS0;

    rc = client.publish(topic, message);
    printf("publish rc = %d\n", rc);
}

void MQTTCloud::messageCallback(MQTT::MessageData &md) {
    MQTT::Message &message = md.message;

    std::string topic{md.topicName.lenstring.data, static_cast<size_t>(md.topicName.lenstring.len)};

    printf("Message arrived: topic: %s, qos %d, retained %d, dup %d, packet id %d\n", topic.c_str(),
           message.qos, message.retained, message.dup, message.id);

    // TODO: check which topic the message is coming from if we need to receive other then scheduling events as well
    std::string payloadMsg(static_cast<char*>(message.payload), message.payloadlen);
    instance->handleIncomingMessage(payloadMsg.c_str());
}

// TODO: if messages come from different topics -> implement dedicated incoming message handlers
void MQTTCloud::handleIncomingMessage(const char *msg) {

    std::vector<scheduleEvents> events;
    controllerEvent data{};

    if (JsonHandler::parseScheduleEvents(msg, events)) {
        for (auto &e : events) {
            printf("event: %lu - %lu\n", e.start, e.end);
            data = {.type = SystemEvent::COLLECTION_ON, .time = e.start};
            if (xQueueSendToBack(controller_q, &data, 0) != pdTRUE) {
                printf("[ERROR]: cloud_q full -> dropped scheduling event.\n");
            }
            data = {.type = SystemEvent::COLLECTION_OFF, .time = e.end};
            if (xQueueSendToBack(controller_q, &data, 0) != pdTRUE) {
                printf("[ERROR]: cloud_q full -> dropped scheduling event.\n");
            }
            vTaskDelay(pdMS_TO_TICKS(20));
        }
        data = {.type = SystemEvent::ALL_EVENTS_RECEIVED, .time = 0};
        xQueueSendToBack(controller_q, &data, 0);
    } else printf("failed to parse json\n");
}




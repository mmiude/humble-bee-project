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
#include <charconv>

MQTTCloud * MQTTCloud::instance = nullptr;

MQTTCloud::MQTTCloud(EventGroupHandle_t event_g, QueueHandle_t controller_queue, QueueHandle_t cloud_queue, const std::string &ipaddress_, int port_) : event_group(event_g), controller_q(controller_queue), cloud_q(cloud_queue), ip_addr(ipaddress_), port(port_),
client(MQTT::Client<IPStackPaho, Countdown, 1024>(IP_stack)) {
    instance = this;

    sub_topics = {"humbleBee/schedule", "humbleBee/command", "humbleBee/config/reporting"};
    pub_topics = {"humbleBee/co2", "humbleBee/bees", "humbleBee/ack"};

    xTaskCreate(MQTTCloud::task_runner, "MQTT_CLOUD", 256 * 8, this, tskIDLE_PRIORITY + 2, &task_handle);
}

void MQTTCloud::task_runner(void *params) {
    auto ins = static_cast<MQTTCloud *>(params);
    ins->run();
}

void MQTTCloud::run() {


    /*xQueueReceive(cloud_q, &data, portMAX_DELAY); // we wait command from shell -> maybe we wait with delay and if no command set's default connection type?
    // first set the transport method: wifi / 4G module -> atm only wifi available
    if (data.type == SystemEvent::WIFI_CREDENTIALS) { // Wi-Fi does not work if domain name is passed instead of ip address atm
        std::shared_ptr<ITransport> transport = std::make_shared<WiFi>(data.credentials.ssid, data.credentials.pwd);
        IP_stack.setTransport(transport);
    }

    if (data.type == SystemEvent::CELLULAR_MODULE) {
        std::shared_ptr<ITransport> transport = std::make_shared<CellularModem>(1, 4, 5, 115200);
        IP_stack.setTransport(transport);
    }*/

    std::shared_ptr<ITransport> transport = std::make_shared<CellularModem>(1, 4, 5, 115200);
    IP_stack.setTransport(transport);
    vTaskDelay(10000); // give module time to get ready before connecting...

    init(); // sync pico's RTC clock -> send boot and calibration status to cloud

    while (true) {
        cloudEvent data{};
        if (xQueueReceive(cloud_q, &data, portMAX_DELAY) == pdPASS) {
            printf("received event from cloud q: %d\n", data.type);
            if (IP_stack.connectNetwork() == 0) {
                if (connect()) {
                    char buf_co2[16];
                    char buf_t[16];
                    if (data.type == SystemEvent::SENSOR_DATA) {
                        std::snprintf(buf_co2, sizeof(buf_co2), "%.2f", data.sensor.co2);
                        std::snprintf(buf_t, sizeof(buf_t), "%d", data.sensor.traffic);

                        publish(buf_co2, pub_topics[0].data());
                        publish(buf_t, pub_topics[1].data());
                    }

                    TickType_t start_t = xTaskGetTickCount();

                    while ((xTaskGetTickCount() - start_t) < pdMS_TO_TICKS(5000)) { // we wait messages to arrive max 5 seconds
                        client.yield(10);
                        EventBits_t bits = xEventGroupWaitBits(event_group, RECEIVED_SCHEDULE_BIT | RECEIVED_INTERVAL_BIT | RECEIVED_COMMAND_BIT, pdTRUE, pdTRUE, 10);
                        if ((bits & (RECEIVED_SCHEDULE_BIT | RECEIVED_INTERVAL_BIT | RECEIVED_COMMAND_BIT)) == (RECEIVED_SCHEDULE_BIT | RECEIVED_INTERVAL_BIT | RECEIVED_COMMAND_BIT)) break;
                    }
                    client.disconnect();
                    vTaskDelay(pdMS_TO_TICKS(500));
                    if (IP_stack.disconnect() != 0) printf("[ERROR]: unable to disconnect socket\n");

                }
                if (IP_stack.disconnectNetwork() != 0) printf("[ERROR]. unable to disconnect network\n");
                else printf("connection closed. back to sleep.\n");
            }
        }
    }
}

bool MQTTCloud::connect() {

    int rc = IP_stack.connect(ip_addr.c_str(), port);;
    for (int i = 0; rc != 0 && i < 3; i++) { // we try tcp connection three times
        rc = IP_stack.connect(ip_addr.c_str(), port);
        printf("rc from TCP connect is %d\n", rc);
    }
    if (rc == -1) return false;

    printf("MQTT connecting\n");
    MQTTPacket_connectData data = MQTTPacket_connectData_initializer;
    data.MQTTVersion = 4;
    data.clientID.cstring = const_cast<char*>("miia123");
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

bool MQTTCloud::init() {
    if (IP_stack.connectNetwork() != 0) return false;
    if (IP_stack.syncTime() != 0) return false; // sync Pico's RTC clock
    if (connect()) {
        EventBits_t bits = xEventGroupWaitBits(event_group, SYSTEM_CALIBRATED | SYSTEM_NOT_CALIBRATED, pdTRUE, pdFALSE, portMAX_DELAY);
        publish("BOOT", pub_topics[2].data());
        if ((bits & SYSTEM_CALIBRATED) != 0) publish("CALIBRATED", pub_topics[2].data());
        if ((bits & SYSTEM_NOT_CALIBRATED) != 0) publish("UNCALIBRATED", pub_topics[2].data());
        client.yield(50);
        /*TickType_t start_t = xTaskGetTickCount();
        while ((xTaskGetTickCount() - start_t) < pdMS_TO_TICKS(5000)) { // we wait messages to arrive max 5 seconds
            client.yield(10);
            bits = xEventGroupWaitBits(event_group, RECEIVED_SCHEDULE_BIT | RECEIVED_INTERVAL_BIT, pdTRUE, pdTRUE, 10);
            if ((bits & (RECEIVED_SCHEDULE_BIT | RECEIVED_INTERVAL_BIT)) == (RECEIVED_SCHEDULE_BIT | RECEIVED_INTERVAL_BIT)) break;
        }*/
        client.disconnect();
        vTaskDelay(pdMS_TO_TICKS(500));
        IP_stack.disconnect();
        if (IP_stack.disconnectNetwork() == 0) return true;
        //return true;
    }
    IP_stack.disconnectNetwork();
    return false;
}

void MQTTCloud::publish(const char *buf, const char *topic) {
    int rc = 0;
    if (!client.isConnected()) {
        printf("not connected\n");
        connect();
    }
    MQTT::Message message{};
    message.retained = false;
    message.dup = false;
    message.payload = const_cast<char*>(buf);
    message.payloadlen = strlen(buf);
    message.qos = MQTT::QOS0;

    rc = client.publish(topic, message);
    printf("publish rc = %d\n", rc);
}

void MQTTCloud::messageCallback(MQTT::MessageData &md) {
    MQTT::Message &message = md.message;

    std::string topic{md.topicName.lenstring.data, static_cast<size_t>(md.topicName.lenstring.len)};
    std::string payloadMsg(static_cast<char*>(message.payload), message.payloadlen);

    printf("Message arrived: topic: %s, qos %d, retained %d, dup %d, packet id %d\n", topic.c_str(),
           message.qos, message.retained, message.dup, message.id);

    if (topic == instance->sub_topics[0]) {
        instance->handleIncomingSchedulingEvents(payloadMsg);
    } else if (topic == instance->sub_topics[1]) {
        instance->handleIncomingCommandEvent(payloadMsg);
    } else if (topic == instance->sub_topics[2]) {
        instance->handleIncomingIntervalEvent(payloadMsg);
    } else printf("received msg from unknown topic.\n");
}

void MQTTCloud::handleIncomingSchedulingEvents(const std::string &msg) {

    std::vector<scheduleEvents> events;
    controllerEvent data{};

    if (msg == "[]") {
        data = {.type = SystemEvent::DELETE_ALL_EVENTS, .time = 0};
        xQueueSendToBack(controller_q, &data, 0);
    }

    else if (JsonHandler::parseScheduleEvents(msg, events)) {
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
        }
        data = {.type = SystemEvent::ALL_EVENTS_RECEIVED, .time = 0};
        xQueueSendToBack(controller_q, &data, 0);
        publish("OK", pub_topics[2].data());
    } else printf("Failed to parse json. No scheduling events sent.\n");
    xEventGroupSetBits(event_group, RECEIVED_SCHEDULE_BIT);
}

void MQTTCloud::handleIncomingCommandEvent(const std::string &msg) {
    // once we have more motors msg could include motor id
    controllerEvent data = {.type = SystemEvent::CALIBRATE_SYSTEM, .id = 0};
    xQueueSendToBack(controller_q, &data, 0);
    xEventGroupSetBits(event_group, RECEIVED_COMMAND_BIT);
}

void MQTTCloud::handleIncomingIntervalEvent(const std::string &msg) {
    uint32_t interval = 0;
    printf("msg: %s\n", msg.c_str());

    auto ec = std::from_chars(msg.data(), msg.data() + msg.size(), interval);
    if (ec.ec == std::errc()) {
        controllerEvent data = {.type = SystemEvent::SET_INTERVAL, .time = interval};
        xQueueSendToBack(controller_q, &data, 0);
    } else {
        printf("[ERROR]: while parsing interval time.\n");
        controllerEvent data = {.type = SystemEvent::SET_INTERVAL, .time = 900}; // send default interval 15min if nothing received during boot from the server
        xQueueSendToBack(controller_q, &data, 0);
    }
    xEventGroupSetBits(event_group, RECEIVED_INTERVAL_BIT);
}




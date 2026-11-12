//
// Created by Mmiud on 11/12/2026.
//

#include "MQTTCloud.h"
#include "SystemTypes.h"
#include "ITransport.h"
#include "WiFi.h"
#include "SntpHelper.h"

MQTTCloud::MQTTCloud(QueueHandle_t cloud_queue, const char *topic_, const char *ipaddress_, int port_) : cloud_q(cloud_queue), topic(topic_), ip_addr(ipaddress_), port(port_),
client(MQTT::Client<IPStackPaho, Countdown>(IP_stack)) {
    connected = false;
    xTaskCreate(MQTTCloud::task_runner, "MQTT_CLOUD", 256 * 8, this, tskIDLE_PRIORITY + 2, &task_handle);
}

void MQTTCloud::task_runner(void *params) {
    auto instance = static_cast<MQTTCloud *>(params);
    instance->run();
}

void MQTTCloud::run() {

    cloudCommand data{};
    xQueueReceive(cloud_q, &data, portMAX_DELAY);
    if (data.type == SystemEvent::WIFI_CREDENTIALS) {
        std::shared_ptr<ITransport> transport = std::make_shared<WiFi>(data.credentials.ssid, data.credentials.pwd);
        IP_stack.setTransport(transport);
    }

    while (true) {
        if (xQueueReceive(cloud_q, &data, pdMS_TO_TICKS(50)) == pdTRUE) {
            if (data.type == SystemEvent::SET_TIME) {
                printf("synch pico's RTC clock\n");
                SntpHelper::addServer("pool.ntp.org");
                SntpHelper::setTimezone(2, 0);
                SntpHelper::startSntpSync();
                vTaskDelay(1000);
                printf("trying to connect MQTT broker\n");
                connect();
            }
            if (data.type == SystemEvent::GET_TIME) {
                publish(data.buffer);
            }
        }
        client.yield(50);
    }
}

void MQTTCloud::connect() {
    int rc = 0;
    if (!connected) {
        rc = IP_stack.connect(ip_addr, port);
        connected = rc == 0;
    }

    if (rc != 1) printf("rc from TCP connect is %d\n", rc);

    printf("MQTT connecting\n");

    MQTTPacket_connectData data = MQTTPacket_connectData_initializer;
    data.MQTTVersion = 3;
    data.clientID.cstring = (char *) "miia123";

    rc = client.connect(data);

    if (rc != 0) {
        printf("rc from MQTT connect is %d\n", rc);
        while (true) {
            tight_loop_contents();
        }
    }
    printf("MQTT connected\n");

    rc = client.subscribe(topic, MQTT::QOS0, messageCallback);
    if (rc != 0) printf("rc from MQTT subscribe is %d\n", rc);
    printf("MQTT subscribed\n");
}

void MQTTCloud::publish(char *buf) {
    int rc = 0;
    if (!client.isConnected()) {
        printf("not connected\n");
        //connect here again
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

    printf("Message arrived: qos %d, retained %d, dup %d, packet id %d\n",
           message.qos, message.retained, message.dup, message.id);
    const auto msg = static_cast<char *>(message.payload);
    msg[message.payloadlen] = '\0';
    printf("Message received: payload - %s\n", msg);

}


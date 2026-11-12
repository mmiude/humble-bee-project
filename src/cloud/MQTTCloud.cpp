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
        if (xQueueReceive(cloud_q, &data, portMAX_DELAY)) {
            if (data.type == SystemEvent::SET_TIME) {
                //printf("synch pico's RTC clock\n");
                //SntpHelper::addServer("pool.ntp.org");
                //SntpHelper::setTimezone(2, 0);
                //SntpHelper::startSntpSync();
                printf("trying to connect MQTT broker\n");
                connect();
            }
        }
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
}

void MQTTCloud::publish(const char *buf) {

}


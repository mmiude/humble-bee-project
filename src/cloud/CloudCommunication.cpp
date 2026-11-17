//
// Created by Mmiud on 11/6/2026.
//

#include "CloudCommunication.h"
#include "SntpHelper.h"
#include "Fmutex.h"
#include "SystemTypes.h"

// TODO: this is probably not needed anymore -> MQTTCloud is handling these
CloudCommunication::CloudCommunication(QueueHandle_t cloud_queue) : cloud_q(cloud_queue) {
   IP_stack = nullptr;
   xTaskCreate(CloudCommunication::task_runner, "CLOUD_TASK", 256 * 4, this, tskIDLE_PRIORITY + 1, &task_handle);
}

void CloudCommunication::task_runner(void *params) {
   auto instance = static_cast<CloudCommunication *>(params);
   instance->run();
}

void CloudCommunication::run() {
   cloudCommand data{};

   while (true) {
      if (xQueueReceive(cloud_q, &data, portMAX_DELAY) == pdPASS) {
         if (data.type == SystemEvent::WIFI_CREDENTIALS) {
            std::cout << "connecting with ssid: " << data.credentials.ssid << "\n";
            IP_stack = std::make_shared<IPStack>(data.credentials.ssid, data.credentials.pwd);
         }
         else if (data.type == SystemEvent::SET_TIME) {
            std::cout << "synch pico's RTC clock" << std::endl;
            SntpHelper::addServer("pool.ntp.org");
            SntpHelper::setTimezone(2, 0);
            SntpHelper::startSntpSync();
         }
      }
   }
}
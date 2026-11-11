//
// Created by Mmiud on 11/9/2026.
//

#ifndef HUMBLE_BEE_PROJECT_SHELL_H
#define HUMBLE_BEE_PROJECT_SHELL_H

#include <functional>
#include <string_view>
#include <vector>
#include <map>

#include "FreeRTOS.h"
#include "queue.h"
#include "task.h"
#include "SystemTypes.h"

class Shell {
public:
    Shell(QueueHandle_t controller_q, QueueHandle_t cloud_q);

private:
    static void task_runner(void *params);
    void run();

    QueueHandle_t controller_queue;
    QueueHandle_t cloud_queue;
    TaskHandle_t task_handle;
    std::vector<scheduleEvents> s_events;
    std::map<std::string, std::function<void()>> commandMap;
    //std::map<std::string, std::function<void(Shell &shell)>> commandMap;

    void initCommandMap();
    static int promptInt(const std::string &prompt);
    static std::string promptString(const std::string &prompt);
    void processLine(const std::string &line);
    void setTime() const;
    void sendCredentials();
    void getCurrentPicoTime();
    void addSchedule();
    void handleJson(std::string_view line); // just for testing
    void printHelp();
    static uint32_t convertToEpoch(int year, int month, int day, int hour, int minute);

};


#endif //HUMBLE_BEE_PROJECT_SHELL_H

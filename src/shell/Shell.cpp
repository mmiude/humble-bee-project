//
// Created by Mmiud on 11/9/2026.
//

#include "Shell.h"

#include <charconv>
#include <iostream>
#include <string>
#include <ctime>
#include <cstdlib>
#include <cstdio>
#include "PicoClock.h"
#include "pico/stdio.h"


Shell::Shell(QueueHandle_t controller_q, QueueHandle_t cloud_q) : controller_queue(controller_q), cloud_queue(cloud_q) {

    xTaskCreate(Shell::task_runner, "SHELL_TASK", 256 * 2, this, tskIDLE_PRIORITY + 1, &task_handle);

    commandMap = {
        {"HELP", std::bind(&Shell::printHelp, this)},
        {"SET",std::bind(&Shell::setInterval, this)},
        {"ADD", std::bind(&Shell::addSchedule, this)},
        {"TIME", std::bind(&Shell::getCurrentPicoTime, this)},
        {"TRANSMIT", std::bind(&Shell::transmitData, this)},
        {"EVENTS", std::bind(&Shell::requestCurrentSchedulingEvents, this)},
        {"CALIBRATE", std::bind(&Shell::startSensorCalibProcess, this)}
    };

}

void Shell::task_runner(void *params) {
    const auto instance = static_cast<Shell *>(params);
    instance->run();
}

void Shell::run() {
    std::string line{};
    //vTaskDelay(pdMS_TO_TICKS(20));
    while (true) {
        int ch = getchar_timeout_us(10);
        if (ch == PICO_ERROR_TIMEOUT) break;
    }

    std::cout << "\n=====================================\n";
    std::cout << " Shell ready\n";
    std::cout << " Type 'help' for available commands\n";
    std::cout << "=====================================\n";

    while (true) {
        line = promptString("> ");
        if (!line.empty()) {
            processLine(line);
        }
    }
}

std::string Shell::promptString(const std::string &prompt) {

    std::string line{};
    std::cout << prompt << std::flush;

    while (true) {
        int ch = getchar_timeout_us(10);

        if (ch != PICO_ERROR_TIMEOUT && ch >= 0) {
            if (ch == '\n' || ch == '\r') {
                std::cout << "\r\n";
                if (!line.empty()) {
                    return line;
                    line.clear();
                }
                std::cout << "> " << std::flush;
            }
            else if (ch == '\b' || ch == 127) {
                if (!line.empty()) {
                    line.pop_back();
                    std::cout << "\b \b" << std::flush;
                }
            } else {
                line.push_back(static_cast<char>(ch));
                std::cout << static_cast<char>(ch) << std::flush;
            }
        } else vTaskDelay(pdMS_TO_TICKS(50));
    }
}

void Shell::processLine(const std::string &line) {
    if (const auto command = commandMap.find(line); command != commandMap.end()) {
        command->second();
    } else std::cout << "[SHELL]: Unknown command. Type 'HELP' for syntax.\n";
}

void Shell::setInterval() const {
    controllerEvent data{};
    uint32_t interval = 0;
    std::string sec = promptString("Give new sending interval (seconds): ");
    auto ec = std::from_chars(sec.data(), sec.data() + sec.size(), interval);
    if (ec.ec == std::errc()) {
        data = {.type = SystemEvent::SET_INTERVAL, .time = interval};
        //printf("Sending new interval: %lu\n", interval);
        xQueueSendToBack(controller_queue, &data, 0);
    }
    else printf("[ERROR]: Failed to send new interval time. Please try again. Integers only\n");
}

void Shell::transmitData() {
    controllerEvent data = {.type = SystemEvent::REQUEST_TRANSMIT, .time = 0};
    xQueueSendToBack(controller_queue, &data, 0);
}

void Shell::getCurrentPicoTime() {
    char buffer[64];
    uint32_t epoch_seconds = PicoClock::getUtcEpoch();
    //std::cout << "current pico time in epoch seconds: " << epoch_seconds << std::endl;
    if (const auto t = PicoClock::getUtcTm(); t != std::nullopt) {
        const std::tm tm = t.value();
        if (std::strftime(buffer, sizeof(buffer), "%d-%m-%Y %H:%M:%S", &tm)) {
            std::cout << "Pico time: " << buffer << std::endl;
        }
    }
}

void Shell::addSchedule() {
    std::vector<scheduleEvents> added_events;
    std::string line{};

    std::cout << "\n --------- Add New Scheduling Entry ---------\n";

    while (true) {
        line.clear();
        line = promptString(R"(Enter start and end time ("year/month/day_hour:min-day_hour:min") or "q" to quit: )");
        if (line == "q") {
            controllerEvent data = {.type = SystemEvent::ALL_EVENTS_RECEIVED, .time = 0};
            xQueueSendToBack(controller_queue, &data, 0);
            break;
        }
        checkSchedulingLine(line);
        vTaskDelay(pdMS_TO_TICKS(200));
     }
}

void Shell::requestCurrentSchedulingEvents() {
    controllerEvent data = {.type = SystemEvent::REQUEST_CURRENT_EVENTS, .time = 0};
    xQueueSendToBack(controller_queue, &data, 0);
}

void Shell::startSensorCalibProcess() {
    controllerEvent data = {.type = SystemEvent::CALIBRATE_CO2_SENSOR, .time = 0};
    xQueueSendToBack(controller_queue, &data, 0);
}

void Shell::printHelp() {
    std::cout << "\n========================================================================\n";
    std::cout << "                           HELP CENTER\n";
    std::cout << " Commands available:\n";
    std::cout << "========================================================================\n";
    std::cout << " 'SET'      -   set new data transmit interval\n";
    std::cout << " 'ADD'      -   add new scheduling event(s)\n";
    std::cout << " 'TIME'     -   print Pico's current RTC clock time\n";
    std::cout << " 'TRANSMIT' -   transmit sensor data and fetch latest events from cloud\n";
    std::cout << " 'EVENTS'   -   print pending events\n";
    std::cout << " 'CALIBRATE'-   start calibration process of the co2 sensor\n";
    std::cout << "========================================================================\n";
}

void Shell::checkSchedulingLine(const std::string &line) {

    int yy{}, mo{}, day_s{}, hour_s{}, min_s{}, day_e{}, hour_e{}, min_e{};
    int parsed = sscanf(line.c_str(), "%d/%d/%d_%d:%d-%d_%d:%d", &yy, &mo, &day_s, &hour_s, &min_s, &day_e, &hour_e, &min_e);

    if (parsed == 8) {
        uint32_t start_epoch = convertToEpoch(yy, mo, day_s, hour_s - 2, min_s);
        uint32_t end_epoch = convertToEpoch(yy, mo, day_e, hour_e - 2, min_e);

        if (end_epoch <= start_epoch) std::cout << "\n[ERROR]: End time must be after start time!\n";
        else {
            controllerEvent data = {.type = SystemEvent::COLLECTION_ON, .time = start_epoch};
            if (xQueueSendToBack(controller_queue, &data, 0) != pdTRUE) {
                printf("[ERROR]: cloud_q full -> dropped scheduling event.\n");
            }
            data = {.type = SystemEvent::COLLECTION_OFF, .time = end_epoch};
            if (xQueueSendToBack(controller_queue, &data, 0) != pdTRUE) {
                printf("[ERROR]: cloud_q full -> dropped scheduling event.\n");
            }
        }
    } else std::cout << "[ERROR]: while parsing line: " << line << "\n";
}

uint32_t Shell::convertToEpoch(int year, int month, int day, int hour, int min) {
    std::tm t{};
    t.tm_year = year - 1900;
    t.tm_mon = month - 1;
    t.tm_mday = day;
    t.tm_hour = hour;
    t.tm_min = min;
    t.tm_sec = 0;
    t.tm_isdst = 0; // UTC

    auto epoch_s = std::mktime(&t);

    return (epoch_s != -1) ? static_cast<uint32_t>(epoch_s) : 0;
}

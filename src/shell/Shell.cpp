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


Shell::Shell(QueueHandle_t controller_q, QueueHandle_t cloud_q) : controller_queue(controller_q), cloud_queue(cloud_q) {

    xTaskCreate(Shell::task_runner, "SHELL_TASK", 256 * 2, this, tskIDLE_PRIORITY + 1, &task_handle);
    Shell::initCommandMap();
}

void Shell::task_runner(void *params) {
    const auto instance = static_cast<Shell *>(params);
    instance->run();
}

void Shell::run() {
    // main task logic here

    std::string line;

    std::cout << "\n=====================================\n";
    std::cout << " Shell ready\n";
    std::cout << " Type 'help' for available commands\n";
    std::cout << "=====================================\n";
    std::cout << "> " << std::flush;

    while (true) {
        if (std::getline(std::cin, line)) {
            if (!line.empty()) {
                if (line.back() == '\r') line.pop_back();
                processLine(line);
            }
            line.clear();
            std::cout << "> " << std::flush;
        }

        vTaskDelay(pdMS_TO_TICKS(20));
    }
}

void Shell::initCommandMap() {
    commandMap = {
        {"HELP", std::bind(&Shell::printHelp, this)},
        {"WIFI",std::bind(&Shell::sendCredentials, this)},
        {"SET", std::bind(&Shell::setTime, this)},
        {"ADD", std::bind(&Shell::addSchedule, this)},
        {"GET", std::bind(&Shell::getCurrentPicoTime, this)}
    };
}

int Shell::promptInt(const std::string &prompt) {
    std::string line;
    int value = 0;
    while (true) {
        std::cout << prompt << std::flush;
        if (std::getline(std::cin, line)) {
            auto res = std::from_chars(line.data(), line.data() + line.size(), value);
            if (res.ec == std::errc{}) return value;
        }
        std::cout << "invalid input. Enter integers only." << std::endl;
    }
}

std::string Shell::promptString(const std::string &prompt) {
    std::string line{};
    std::cout << prompt << std::flush;
    if (std::getline(std::cin, line)) {
        if (line.back() == '\r') line.pop_back();
    }
    return line;
}

void Shell::processLine(const std::string &line) {
    if (const auto command = commandMap.find(line); command != commandMap.end()) {
        command->second();
    } else std::cout << "Unknown command. Type 'HELP' for syntax.\n";
}

void Shell::setTime() const {
    cloudCommand data{};
    data.type = SystemEvent::SET_TIME;
    xQueueSendToBack(cloud_queue, &data, 0);
}

void Shell::sendCredentials() {
    const std::string ssid = promptString("Enter SSID: ");
    const std::string pwd = promptString("Enter PWD: ");
    cloudCommand data{};
    data.type = SystemEvent::WIFI_CREDENTIALS;
    snprintf(data.credentials.ssid, sizeof(data.credentials.ssid), "%s", ssid.c_str());
    snprintf(data.credentials.pwd, sizeof(data.credentials.pwd), "%s", pwd.c_str());
    xQueueSendToBack(cloud_queue, &data, 0); // testing to set the time using wi-fi connection
}

void Shell::getCurrentPicoTime() {
    uint32_t epoch_seconds = PicoClock::getUtcEpoch();
    std::cout << "current pico time in epoch seconds: " << epoch_seconds << std::endl;
    if (const auto t = PicoClock::getUtcTm(); t != std::nullopt) {
        const std::tm tm = t.value();
        char buffer[64];
        if (std::strftime(buffer, sizeof(buffer), "%d-%m-%Y %H:%M:%S", &tm)) {
            std::cout << "Pico time: " << buffer << std::endl;
        }
    }
}

void Shell::addSchedule() {
    bool addMore = true;

    while (addMore) {
        std::cout << "\n ******* Add New Scheduling Entry *******\n";

        std::cout << "Enter START Time:\n"; // yhellä formaatilla koko rimpsu
        int year_s = promptInt(" Year: ");
        int month_s = promptInt(" Month (1-12): ");
        int day_s = promptInt(" Day (1-31): ");
        int hour_s = promptInt(" Hour (0-23) ");
        int min_s = promptInt(" Minute (0-59) ");

        uint32_t startEpoch_s = convertToEpoch(year_s, month_s, day_s, hour_s, min_s);

        std::cout << "\nEnter END Time:\n";
        int year_e = promptInt(" Year: ");
        int month_e = promptInt(" Month (1-12): ");
        int day_e = promptInt(" Day (1-31): ");
        int hour_e = promptInt(" Hour (0-23) ");
        int min_e = promptInt(" Minute (0-59) ");

        uint32_t endEpoch_s = convertToEpoch(year_e, month_e, day_e, hour_e, min_e);

        if (endEpoch_s <= startEpoch_s) std::cout << "\n[ERROR] End time must be after start time!\n";
        else {
            scheduleEvents event = {.start = startEpoch_s, .end = endEpoch_s};
            if (s_events.size() < MAX_SCHEDULING_EVENTS_PER_BATCH ) s_events.push_back(event);
            else {
                std::cout << "Entries full. Sending to controller.\n";
                addMore = false;
            }
        }
        std::string line;
        std::cout << "\n Add another scheduling entry? (y/n): " << std::flush;
        if (std::getline(std::cin, line)) {
            if (line == "n\r" || line == "N\r") addMore = false;
        }
     }

    systemCommand cmd = {.type = SystemEvent::UPDATE_SCHEDULE, .schedule = {.scheduleId = 0, .eventCount = s_events.size(), .events{}}};
    for (auto index = 0; const auto &e : s_events) {
        cmd.schedule.events[index++] = e;
    }
    xQueueSendToBack(controller_queue, &cmd, 0);
}

void Shell::handleJson(std::string_view line) {

}

void Shell::printHelp() {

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

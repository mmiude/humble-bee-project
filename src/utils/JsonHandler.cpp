//
// Created by Mmiud on 11/6/2026.
//

#include <iostream>
#include "JsonHandler.h"

#include <charconv>


CommandType JsonHandler::checkEventType(std::string_view json) {
    jsmn_parser parser;
    jsmn_init(&parser);
    std::vector<jsmntok_t> tokens(20);

    if (const int tokens_n = jsmn_parse(&parser, json.data(), json.length(), tokens.data(), tokens.size()); tokens_n < 1 || tokens[0].type != JSMN_OBJECT) {
        std:: cout << "Object expected" << std::endl;
        return CommandType::UNKNOWN;
    }

    const int index = checkToken(json, tokens.data(), tokens.size(), "event");

    if (index == -1) return CommandType::UNKNOWN;

    const auto& value_t = tokens[index + 1];
    const std::string_view value = json.substr(value_t.start, value_t.end - value_t.start);

    if (value == "schedule") return CommandType::UPDATE_SCHEDULE;
    if (value == "calibrate") return CommandType::CALIBRATE_SYSTEM;

    return CommandType::UNKNOWN;

}

bool JsonHandler::parseScheduleEvents(std::string_view json, std::vector<scheduleEvents>& events, int& event_id) {
    jsmn_parser parser;
    jsmn_init(&parser);
    std::vector<jsmntok_t> tokens(128);
    scheduleEvents schedule_event{};

    events.clear(); // make sure there's no old events

    if (const int tokens_n = jsmn_parse(&parser, json.data(), json.length(), tokens.data(), tokens.size()); tokens_n < 1 || tokens[0].type != JSMN_OBJECT) {
        std:: cout << "Object expected" << std::endl;
        return false;
    }

    int index = checkToken(json, tokens.data(), tokens.size(), "events");
    if (index == -1) return false;

    const jsmntok_t& array_t = tokens[index + 1];
    if (array_t.type != JSMN_ARRAY) return false;

    index += 2;
    std::cout << "array token size: " << array_t.size << std::endl;

    for (int i = 0; i < array_t.size; i++) {
        const auto& value_t = tokens[index++];
        std::cout << "value_t: " << json.substr(value_t.start, value_t.end - value_t.start) << "size" << value_t.size <<  std::endl;
        for (int k = 0; k < value_t.size; k++) {
            auto key = json.substr(tokens[index].start, tokens[index].end - tokens[index].start);
            ++index;
            auto value = json.substr(tokens[index].start, tokens[index].end - tokens[index].start);
            ++index;
            if (key == "start") {
                if (auto [ptr, ec] = std::from_chars(value.data(), value.data() + value.size(), schedule_event.start); ec != std::errc{}) return false; // if conversion is not possible
            }
            else if (key == "end") {
                if (auto [ptr, ec] = std::from_chars(value.data(), value.data() + value.size(), schedule_event.end); ec != std::errc{}) return false; // if conversion is not possible
            }
        }
        events.push_back(schedule_event);
    }
    return true;
}

bool JsonHandler::parseCommand(std::string_view json, std::vector<int>& motor_ids, int& event_id) {
    // "event": "command", "id" : index number to SystemCommands
    return true;
}

void JsonHandler::serializeToJson() {

}

// private helper finds expected key and returns its index -> if not found returns -1
int JsonHandler::checkToken(std::string_view json, const jsmntok_t* tokens, uint16_t tokens_n, std::string_view expected_key) {
    for (int i = 1; i < tokens_n; i++) {
        if (tokens[i].type == JSMN_STRING) {
            if (size_t token_length = tokens[i].end - tokens[i].start; token_length == expected_key.length() && (json.substr(tokens[i].start, token_length) == expected_key)) {
                std::cout << "key " << expected_key << " found from json" << std::endl;
                return i;
            }
        }
        i++;
    }
    return -1;
}

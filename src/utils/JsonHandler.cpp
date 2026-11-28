//
// Created by Mmiud on 11/6/2026.
//

#include <iostream>
#include "JsonHandler.h"

#include <charconv>


SystemEvent JsonHandler::checkEventType(std::string_view json) {
    jsmn_parser parser;
    jsmn_init(&parser);
    std::vector<jsmntok_t> tokens(20);

    if (const int tokens_n = jsmn_parse(&parser, json.data(), json.length(), tokens.data(), tokens.size()); tokens_n < 1 || tokens[0].type != JSMN_OBJECT) {
        std:: cout << "Object expected" << std::endl;
        return SystemEvent::UNKNOWN;
    }

    const int index = checkToken(json, tokens.data(), tokens.size(), "event");

    if (index == -1) return SystemEvent::UNKNOWN;

    const auto& value_t = tokens[index + 1];
    const std::string_view value = json.substr(value_t.start, value_t.end - value_t.start);

    //if (value == "schedule") return SystemEvent::UPDATE_SCHEDULE;
    //if (value == "calibrate") return SystemEvent::CALIBRATE_SYSTEM;

    return SystemEvent::UNKNOWN;

}

bool JsonHandler::parseScheduleEvents(std::string_view json, std::vector<scheduleEvents>& events) {

    std::cout << "parsing line: " << json << std::endl;

    jsmn_parser parser;
    jsmn_init(&parser);
    std::vector<jsmntok_t> tokens(128);
    scheduleEvents schedule_event{};

    events.clear(); // make sure there's no old events

    if (const int tokens_n = jsmn_parse(&parser, json.data(), json.length(), tokens.data(), tokens.size()); tokens_n < 1 || tokens[0].type != JSMN_ARRAY) {
        std:: cout << "Array expected" << std::endl;
        return false;
    }

    int pairs = tokens[0].size;
    printf("Num of pairs: %d\n", pairs);

    int index = 1;
    for (int i = 0; i < pairs; i++) {
        auto start_t = tokens[++index];
        auto end_t = tokens[++index];

        if (auto [ptr, ec] = std::from_chars(json.data() + start_t.start, json.data() + start_t.end, schedule_event.start); ec != std::errc{}) return false;
        if (auto [ptr, ec] = std::from_chars(json.data() + end_t.start, json.data() + end_t.end, schedule_event.end); ec != std::errc{}) return false;

        printf("start: %lu, end: %lu\n", schedule_event.start, schedule_event.end);
        events.push_back(schedule_event);
        ++index;
    }

    /*int index = checkToken(json, tokens.data(), tokens.size(), "events");
    if (index == -1) return false;*/

    /*const jsmntok_t& array_t = tokens[index + 1];
    if (array_t.type != JSMN_ARRAY) return false;

    index += 2;
    std::cout << "array token size: " << array_t.size << std::endl;

    for (int i = 0; i < array_t.size; i++) {
        const auto& value_t = tokens[index++];
        std::cout << "value_t: " << json.substr(value_t.start, value_t.end - value_t.start) << "size" << value_t.size <<  std::endl;
        auto start_value = json.substr(tokens[index].start, tokens[index].end - tokens[index].start);
        ++index;
        auto end_value = json.substr(tokens[index].start, tokens[index].end - tokens[index].start);
        ++index;
        if (auto [ptr, ec] = std::from_chars(start_value.data(), start_value.data() + start_value.size(), schedule_event.start); ec != std::errc{}) return false; // if conversion is not possible
        if (auto [ptr, ec] = std::from_chars(end_value.data(), end_value.data() + end_value.size(), schedule_event.end); ec != std::errc{}) return false; // if conversion is not possible
        events.push_back(schedule_event);
    }*/
    return true;
}

bool JsonHandler::parseCommand(std::string_view json, std::vector<int>& motor_ids, int& event_id) {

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

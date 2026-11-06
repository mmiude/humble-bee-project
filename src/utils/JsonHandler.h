//
// Created by Mmiud on 11/6/2026.
//

#ifndef HUMBLE_BEE_PROJECT_JSONHANDLER_H
#define HUMBLE_BEE_PROJECT_JSONHANDLER_H

#include <string_view>
#include <vector>
#define JSMN_STATIC
#include "jsmn.h"
#include "SystemTypes.h"
#include <cstdint>


class JsonHandler {
public:
    static CommandType checkEventType(std::string_view json);
    static bool parseScheduleEvents(std::string_view json, std::vector<scheduleEvents>& events, int& event_id);
    static bool parseCommand(std::string_view json, std::vector<int>& motor_ids, int& event_id);
    static void serializeToJson(); // think about later -> for serializing outgoing messages to cloud
private:
    static int checkToken(std::string_view json, const jsmntok_t* tokens, uint16_t tokens_n, std::string_view expected_key);
};


#endif //HUMBLE_BEE_PROJECT_JSONHANDLER_H

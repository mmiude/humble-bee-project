//
// Created by Mmiud on 11/6/2026.
//

#ifndef HUMBLE_BEE_PROJECT_CLOUDCOMMUNICATION_H
#define HUMBLE_BEE_PROJECT_CLOUDCOMMUNICATION_H

#include <memory>
#include "CellularModem.h"

class CloudCommunication {
public:
    CloudCommunication(std::shared_ptr<CellularModem>modem_);

private:
    static void task_runner(void *params);
    void run();

    std::shared_ptr<CellularModem> modem;
};


#endif //HUMBLE_BEE_PROJECT_CLOUDCOMMUNICATION_H

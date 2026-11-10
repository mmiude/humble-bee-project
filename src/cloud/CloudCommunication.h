//
// Created by Mmiud on 11/6/2026.
//

#ifndef HUMBLE_BEE_PROJECT_CLOUDCOMMUNICATION_H
#define HUMBLE_BEE_PROJECT_CLOUDCOMMUNICATION_H

#include <memory>
#include "CellularModem.h"
#include "IPStack.h"


class CloudCommunication {
public:
    explicit CloudCommunication(QueueHandle_t cloud_queue);

private:
    static void task_runner(void *params);
    void run();

    TaskHandle_t task_handle;
    QueueHandle_t cloud_q;
    //std::shared_ptr<CellularModem> modem;
    std::shared_ptr<IPStack> IP_stack;
};


#endif //HUMBLE_BEE_PROJECT_CLOUDCOMMUNICATION_H

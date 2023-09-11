/*
* Copyright (c) 2023 Qualcomm Innovation Center, Inc. All rights reserved.
* SPDX-License-Identifier: BSD-3-Clause-Clear
*/

#include <cstring>
#include <iostream>
#include <unistd.h>
#include <condition_variable>
#include <mutex>
#include <queue>

#include <DSMClient.h>

/* Queue to hold server messages */
std::queue <struct sDCMSockMsgData> msgQueue;
std::mutex msgQueue_lock;
std::condition_variable msgQueue_cond;

/* Socket Message Handle Function */
int handleDSMMsg(struct sDCMSockMsgData message)
{
    /* Push to message queue for later processing. */
    std::unique_lock<std::mutex> lock(msgQueue_lock);
    msgQueue.push(message);
    msgQueue_cond.notify_all();
    return 0;
}

int main(int argc, char** argv)
{
    char myname[MAX_NAME_LENGTH], mypid[MAX_NAME_LENGTH/2];
    snprintf(myname, MAX_NAME_LENGTH/2, "%s", argv[0]);
    snprintf(mypid , MAX_NAME_LENGTH/2, ".%d", getpid());
    strlcat(myname, mypid, MAX_NAME_LENGTH/2);

    uint32_t ev_mask = EVENT_TYPE_KEY | EVENT_TYPE_CUSTOM;

    /* Register as client to DSM with a handler*/
    int sock_fd = DSMRegisterClient(myname, handleDSMMsg, ev_mask);

    /* Main Thread */
    std::cout << "Starting DSM Client main thread!" << std::endl;
    while(1) {
        /* Wait until the queue is not empty and handle msgs */
        std::unique_lock<std::mutex> lock(msgQueue_lock);
        msgQueue_cond.wait(lock, [&] {return !msgQueue.empty(); });
        struct sDCMSockMsgData message = msgQueue.front();
        msgQueue.pop();

        std::cout << "Current state: "<< message.current_state << std::endl;
        std::cout << "Next state: "<< message.next_state << std::endl;
        std::cout << "Event: ("<< message.event_type << ", " << message.event_subtype
                  << ", " << message.event_value << ")"<< std::endl;

        if(message.msg_type == S2C_EVENT_NOTIFY) {
            std::cout << "Received S2C_EVENT_NOTIFY" << std::endl;
        } else if(message.msg_type == S2C_TRANSITION_INIT_NOTIFY) {
            std::cout << "Received S2C_TRANSITION_INIT_NOTIFY" << std::endl;
            struct sDCMSockMsgData reply;
            reply.current_state = message.current_state;
            reply.next_state = message.next_state;
            reply.msg_type = (eDSMSockMsgType)(rand() % 4 + 4); //Random C2S ack
            DSMSendTransitionAck(sock_fd, reply);
        } else if(message.msg_type == S2C_TRANSITION_COMPLETE_NOTIFY) {
            std::cout << "Received S2C_TRANSITION_COMPLETE_NOTIFY." << std::endl;
        }
    }
    return 0;
}

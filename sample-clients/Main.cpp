/*
* Copyright (c) 2023 Qualcomm Innovation Center, Inc. All rights reserved.
* SPDX-License-Identifier: BSD-3-Clause-Clear
*/

#include <cstring>
#include <iostream>

#include <condition_variable>
#include <mutex>
#include <queue>

#include <DSMClient.h>

/* Queue to hold server messages */
std::queue <struct sDCMSockMsgData* > msgQueue;
std::mutex msgQueue_lock;
std::condition_variable msgQueue_cond;

/* Socket Message Handle Function */
int handleDSMMsg(struct sDCMSockMsgData message_data)
{
    /* Push to message queue for later processing. */
    struct sDCMSockMsgData message;
    message.msg_type = message_data.msg_type;
    message.current_state = message_data.current_state;
    message.next_state = message_data.next_state;
    message.event_type = message_data.event_type;

    std::unique_lock<std::mutex> lock(msgQueue_lock);
    msgQueue.push(&message);
    msgQueue_cond.notify_all();
    return 0;
}

int main()
{
    /* Register as client to DSM with a handler*/
    int sock_fd = DSMRegisterClient(handleDSMMsg);

    /* Main Thread */
    std::cout << "Starting DSM Client main thread!" << std::endl;
    while(1) {
        /* Wait until the queue is not empty and handle msgs */
        std::unique_lock<std::mutex> lock(msgQueue_lock);
        msgQueue_cond.wait(lock, [&] {return !msgQueue.empty(); });
        struct sDCMSockMsgData *message = (struct sDCMSockMsgData*)msgQueue.front();
        msgQueue.pop();

        std::cout << "Current state: "<< message->current_state << std::endl;
        std::cout << "Next state: "<< message->next_state << std::endl;
        std::cout << "Event type: "<< message->event_type << std::endl;
        //std::cout << "Event name: "<< message->event.ev_name << std::endl;
        if(message->msg_type == S2C_EVENT_NOTIFY) {
            std::cout << "Ack S2C_EVENT_NOTIFY" << std::endl;
        } else if(message->msg_type == S2C_TRANSITION_INIT_NOTIFY) {
            std::cout << "Ack S2C_TRANSITION_INIT_NOTIFY" << std::endl;
            struct sDCMSockMsgData message_data;
            message_data.current_state = message->current_state;
            message_data.next_state = message->next_state;
            message_data.msg_type = C2S_TRANSITION_ACK_NOACT; //TODO: Randomize.
            DSMSendTransitionAck(sock_fd, message_data);
        } else if(message->msg_type == S2C_TRANSITION_COMPLETE_NOTIFY) {
            std::cout << "Ack S2C_TRANSITION_COMPLETE_NOTIFY." << std::endl;
        }


    }
    return 0;
}

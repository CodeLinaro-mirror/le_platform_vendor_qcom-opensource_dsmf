/*
* Copyright (c) 2023 Qualcomm Innovation Center, Inc. All rights reserved.
* SPDX-License-Identifier: BSD-3-Clause-Clear
*/

#define _GNU_SOURCE

#include <errno.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <unistd.h>

#include <DSMClient.h>

static struct sDSMClientData client;

int DSMClientSockInit()
{
    fprintf(stdout, "Trying to connect to DSM Server.");
    /* Set the server Attributes */
    struct sockaddr_un serv_addr;
    memset(&serv_addr, 0, sizeof(serv_addr));
    serv_addr.sun_family = AF_UNIX;
    strncpy(serv_addr.sun_path, SOCK_PATH, sizeof(serv_addr.sun_path)-1);

    /* Create Unix Socket */
    int sock_fd = socket(AF_UNIX, SOCK_STREAM | SOCK_CLOEXEC | SOCK_NONBLOCK, 0);

    if(sock_fd < 0) {
        fprintf(stderr, "Error: create client_socket socket\n");
        return -1;
    }

    /* Connect to the server */
    int len = strlen(serv_addr.sun_path) + sizeof(serv_addr.sun_family);
    if (connect(sock_fd, (struct sockaddr *)&serv_addr, len) == -1) {
        fprintf(stderr, "Error: Connect %s", strerror(errno));
        return -1;
    }

    fprintf(stdout, "Connected to DSM Server.\n");
    return sock_fd;
}

void triggerCallback(struct sDCMSockMsgData message_data)
{
    // Create obj and pass on to callback fn.
    struct sDCMSockMsgData message;
    message.msg_type = message_data.msg_type;
    message.current_state = message_data.current_state;
    message.next_state = message_data.next_state;
    message.event_type = message_data.event_type;

    if(message.msg_type == S2C_REGISTER_ACK) {
        fprintf(stdout, "Registeration acknowledgement received.\n");
        // No need to call callback fn.
    } else if (message.msg_type == S2C_EVENT_NOTIFY) {
        fprintf(stdout, "Event notification received.\n");
        client.callback_function(message);
    } else if(message.msg_type == S2C_TRANSITION_INIT_NOTIFY) {
        fprintf(stdout, "State transition start notification received.\n");
        client.callback_function(message);
    } else if(message.msg_type == S2C_TRANSITION_COMPLETE_NOTIFY) {
        fprintf(stdout, "State transition complete notification received.\n");
        client.callback_function(message);
    } else {
        fprintf(stderr, "Callback is not Known, Message Ignored.\n");
    }
}

static void* SockListenerClient(void* obj)
{
    //Socket listener thread
    fprintf(stdout, "Starting socket listener thread!\n");
    int sock_fd = *((int *) obj);
    free(obj);
    fd_set readfds;
    int highest_fd;

    /* Send registration request to Server */
    struct sDCMSockMsgData to_send;
    to_send.msg_type = C2S_REGISTER_CLIENT;
    fprintf(stdout, "Sending Register request to server.\n");
    if (send(sock_fd, &to_send, sizeof(to_send), 0) == -1) {
        fprintf(stderr,"Error:send %s", strerror(errno));
    }

    while(1) {
        /* Clear the fdset and add client socket to it*/
        FD_ZERO(&readfds);
        FD_SET(sock_fd, &readfds);
        highest_fd = sock_fd;

        /* Wait for an activity on the socket */
        int activity = select( highest_fd + 1 , &readfds , NULL , NULL , NULL);
        if ((activity < 0) && (errno!=EINTR)) {
            fprintf(stderr, "Error: select %s highest_fd= %d", strerror(errno), highest_fd);
        }
        /* If activity on socket , then its an incoming message from server */
        if (FD_ISSET(sock_fd, &readfds)) {
            struct sDCMSockMsgData to_recv;
            int valread = recv(sock_fd, (void *)&to_recv, sizeof(to_recv), 0);
            if (valread == 0) {
                fprintf(stdout, "Server closed connection.\n");
                close(sock_fd);
                pthread_exit(NULL);
            } else {
                /* Trigger the Respective Callback Function */
                triggerCallback(to_recv);
            }
        }
    }
}

int DSMRegisterClient(CALLBACK_FUNCTION cb)
{
    client.callback_function = cb;

    /* Create socket and connect to server*/
    int *client_socket = (int*) malloc(sizeof(*client_socket));
    *client_socket = DSMClientSockInit();

    /* Create thread for comunicating with DSM Server */
    pthread_attr_t attr;
    if (!pthread_attr_init(&attr)) {
        pthread_attr_setschedpolicy(&attr, SCHED_BATCH);
        if (!pthread_attr_setdetachstate(&attr,
                                         PTHREAD_CREATE_DETACHED)) {
            pthread_t sock_listener;
            if (pthread_create(&sock_listener, &attr, SockListenerClient, client_socket)) {
                fprintf(stderr, "Error: sock_listener creation.\n");
            }
        }
        pthread_attr_destroy(&attr);
    }
    return *client_socket;
}

void DSMSendTransitionAck(int sock_fd, struct sDCMSockMsgData msg_data){
    fprintf(stdout,"Sending transition acknowledgemet to server.\n");
    if (send(sock_fd, &msg_data, sizeof(msg_data), 0) == -1) {
        fprintf(stderr, "Error:send %s", strerror(errno));
    }
}

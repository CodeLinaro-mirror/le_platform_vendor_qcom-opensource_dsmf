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
#include <sys/inotify.h>

#include <DSMClient.h>

#define EVENT_SIZE  ( sizeof (struct inotify_event) )
#define BUF_LEN     ( 1024 * ( EVENT_SIZE + 16 ) )

static struct sDSMClientData client;

static struct clientSockets {
    int ack_sock;
    int event_sock;
}client_sockets;

int getnotified()
{
    fprintf(stdout, "Waiting to get notified when server starts.\n");
    int fd,wd;
    int length, i = 0;
    char buffer[BUF_LEN];
    int file_modified = 0;
    fd = inotify_init();
    if (fd <0) {
        fprintf(stderr, "Error: initilaizing inotify \n");
        return -1;
    }

    wd = inotify_add_watch( fd,ACK_SOCK_PATH, IN_CREATE | IN_ATTRIB );

    while ( !file_modified ) {
        length = read( fd, buffer, BUF_LEN );
        if ( length < 0 ) {
            break;
        }
        for(int i=0;i<length;) {
            struct inotify_event *event = ( struct inotify_event *) &buffer[ i ];
            if ( event->mask & IN_ATTRIB) {
                fprintf(stdout, "The %s was modified.\n",ACK_SOCK_PATH);
                file_modified = 1;
            } else if ( (event->mask & IN_CREATE) ) {
                fprintf(stdout, "The %s is created.\n",ACK_SOCK_PATH);
                file_modified = 1;
            }
            i += EVENT_SIZE + event->len;
        }
    }
    inotify_rm_watch( fd, wd );
    close( fd );
    return 0;
}

int DSMClientSockInit()
{
    fprintf(stdout, "Trying to connect to DSM Server.\n");
    struct sockaddr_un serv_addr;
    int attempt = 0, ret = -1, len = 0;
    while(1) {
        if(access(ACK_SOCK_PATH,F_OK) != -1) {
            break;
        }
    }
    do {
        fprintf(stdout, "Trying to connect to DSM Server. Attempt %d\n", ++attempt);
        /* Create ack Socket */
        memset(&serv_addr, 0, sizeof(serv_addr));
        serv_addr.sun_family = AF_UNIX;
        strlcpy(serv_addr.sun_path, ACK_SOCK_PATH, sizeof(serv_addr.sun_path)-1);
        client_sockets.ack_sock = socket(AF_UNIX, SOCK_STREAM | SOCK_CLOEXEC | SOCK_NONBLOCK, 0);
        if(client_sockets.ack_sock < 0) {
            fprintf(stderr, "Error: create ack_sock \n");
            goto retry;
        }
        len = strlen(serv_addr.sun_path) + sizeof(serv_addr.sun_family);
        if (connect(client_sockets.ack_sock, (struct sockaddr *)&serv_addr, len) == -1) {
            fprintf(stderr, "Error(%s): Connect to %s\n", strerror(errno), ACK_SOCK_PATH);
            goto retry;
        }
        /* Create event Socket */
        memset(&serv_addr, 0, sizeof(serv_addr));
        serv_addr.sun_family = AF_UNIX;
        strlcpy(serv_addr.sun_path, EVENT_SOCK_PATH, sizeof(serv_addr.sun_path)-1);
        client_sockets.event_sock = socket(AF_UNIX, SOCK_STREAM | SOCK_CLOEXEC | SOCK_NONBLOCK, 0);
        if(client_sockets.event_sock < 0) {
            fprintf(stdout, "Error: create event_sock \n");
            goto retry;
        }
        len = strlen(serv_addr.sun_path) + sizeof(serv_addr.sun_family);
        if (connect(client_sockets.event_sock, (struct sockaddr *)&serv_addr, len) == -1) {
            fprintf(stderr, "Error(%s): Connect to %s\n", strerror(errno), EVENT_SOCK_PATH);
            goto retry;
        }
        /* Send registration request to Server */
        struct sDCMSockMsgData to_send;
        to_send.msg_type = C2S_REGISTER_CLIENT;
        to_send.event_mask = client.event_mask;
        snprintf(to_send.client_name, MAX_NAME_LENGTH, "%s", client.name);
        fprintf(stdout, "Sending Register request to server.\n");
        if (send(client_sockets.ack_sock, &to_send, sizeof(to_send), 0) == -1) {
            fprintf(stderr,"Error:send %s\n", strerror(errno));
            break;
        }
        ret = 0;
        break;
retry:
       getnotified();
       continue;
    } while(attempt < MAX_RECONNECTIONS);
    if(ret == 0)
        fprintf(stdout, "Connected to DSM Server.\n");
    return ret;
}

void triggerCallback(struct sDCMSockMsgData message)
{
    // Pass on message to callback fn.
    if(message.msg_type == S2C_REGISTER_ACK) {
        fprintf(stdout, "Registration acknowledgement received.\n");
        // No need to call callback fn.
    } else if (message.msg_type == S2C_EVENT_NOTIFY ||
               message.msg_type == S2C_TRANSITION_INIT_NOTIFY ||
               message.msg_type == S2C_TRANSITION_COMPLETE_NOTIFY) {
        fprintf(stdout, "Server notified: %d\n", message.msg_type);
        client.callback_function(message);
    } else {
        fprintf(stderr, "Unknown notification, Message Ignored.\n");
    }
}

static void* SockListenerClient(void* obj)
{
    //Socket listener thread
    fprintf(stdout, "Starting socket listener thread!\n");
    fd_set readfds;
    int highest_fd;

    while(1) {
        /* Clear the fdset and add client socket to it*/
        FD_ZERO(&readfds);
        FD_SET(client_sockets.ack_sock, &readfds);
        highest_fd = client_sockets.ack_sock;

        /* Wait for an activity on the socket */
        int activity = select( highest_fd + 1 , &readfds , NULL , NULL , NULL);
        if ((activity < 0) && (errno!=EINTR)) {
            fprintf(stderr, "Error: select %s highest_fd= %d\n", strerror(errno), highest_fd);
        }
        /* If activity on socket , then its an incoming message from server */
        if (FD_ISSET(client_sockets.ack_sock, &readfds)) {
            struct sDCMSockMsgData to_recv;
            int valread = recv(client_sockets.ack_sock, (void *)&to_recv, sizeof(to_recv), 0);
            if (valread == 0) {
                fprintf(stderr, "Error: Server closed connection.\n");
                close(client_sockets.ack_sock);
                close(client_sockets.event_sock);
                DSMClientSockInit();
            } else {
                /* Trigger the Respective Callback Function */
                triggerCallback(to_recv);
            }
        }
    }
}

int DSMRegisterClient(char* myname, CALLBACK_FUNCTION cb, uint32_t ev_mask)
{
    snprintf(client.name, MAX_NAME_LENGTH, "%s", myname);
    client.callback_function = cb;
    client.event_mask = ev_mask;

    /* Connect to server */
    int ret = DSMClientSockInit();
    if (ret < 0) {
        fprintf(stderr, "Error: Failed to create DSM client socket.\n");
        return ret;
    }

    /* Create thread for comunicating with DSM Server */
    pthread_attr_t attr;
    if (!pthread_attr_init(&attr)) {
        if (!pthread_attr_setdetachstate(&attr, PTHREAD_CREATE_DETACHED)) {
            pthread_t sock_listener;
            if (pthread_create(&sock_listener, &attr, SockListenerClient, NULL)) {
                fprintf(stderr, "Error: socket listener thread creation.\n");
                return -1;
            }
        }
        pthread_attr_destroy(&attr);
    }
    return ret;
}

void DSMSendTransitionAck(struct sDCMSockMsgData msg_data){
    fprintf(stdout,"Sending transition acknowledgemet to server.\n");
    if (send(client_sockets.ack_sock, &msg_data, sizeof(msg_data), 0) == -1) {
        fprintf(stderr, "Error:send %s\n", strerror(errno));
    }
}

void DSMSendCustomEvent(struct sDCMEventMsgData custom_event){
    fprintf(stdout,"Sending custom event to event server.\n");
    if (send(client_sockets.event_sock, &custom_event, sizeof(custom_event), 0) == -1) {
        fprintf(stderr, "Error:send %s\n", strerror(errno));
    }
}

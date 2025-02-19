/*
* Copyright (c) 2023 Qualcomm Innovation Center, Inc. All rights reserved.
* SPDX-License-Identifier: BSD-3-Clause-Clear
*/

#include <dirent.h>
#include <fcntl.h>
#include <poll.h>
#include <stdlib.h>
#include <unistd.h>

#include <linux/input.h>
#include <sys/socket.h>
#include <sys/un.h>

#include <atomic>
#include <bitset>
#include <chrono>
#include <condition_variable>
#include <iostream>
#include <map>
#include <mutex>
#include <queue>
#include <string>
#include <vector>
#include <sys/stat.h>

#include <DSMClient.h>

#include "DeviceStateManager.h"

typedef std::unordered_map<enum eDSMSockMsgType, std::string> SockMsgMap;
const SockMsgMap eDSMSockMsgType_map = {
    { eDSMSockMsgType::C2S_REGISTER_CLIENT, "C2S_REGISTER_CLIENT"},
    { eDSMSockMsgType::S2C_REGISTER_ACK, "S2C_REGISTER_ACK"},
    { eDSMSockMsgType::S2C_EVENT_NOTIFY, "S2C_EVENT_NOTIFY"},
    { eDSMSockMsgType::S2C_TRANSITION_INIT_NOTIFY, "S2C_TRANSITION_INIT"},
    { eDSMSockMsgType::C2S_TRANSITION_ACK_NOACT, "C2S_TRANSITION_NOACT"},
    { eDSMSockMsgType::C2S_TRANSITION_ACK_ACT_PENDING, "C2S_ACK_PENDING"},
    { eDSMSockMsgType::C2S_TRANSITION_PROCESSED_SUCCESS, "C2S_TRANSITION_SUCCESS"},
    { eDSMSockMsgType::C2S_TRANSITION_PROCESSED_FAILURE, "C2S_TRANSITION_FAILURE"},
    { eDSMSockMsgType::S2C_TRANSITION_COMPLETE_NOTIFY, "S2C_TRANSITION_COMPLETE"},
    { eDSMSockMsgType::DSM_SOCK_MSG_MAX, "DSM_SOCK_MSG_MAX"},
};

#define KEY_INPUT_DEVICE "/dev/input/event0"
#define SEC_TO_USEC 1000000L
#define PRESSTIMEOUT 500000L          /*0.5 sec*/
#define VERYLONGPRESSTIMEOUT 3500000L /*3.5 sec*/

/* Global pointer to DeviceStateManager object */
DeviceStateManager* dsm;

/* Array to store client names and event type mask information */
sDSMClientData clientsData[MAX_CLIENTS+1]= {0};

/* Variables to track transition ack timeouts */
static const auto ACK_WAIT_TIME_MS = 50;
std::mutex ackMutex;
std::condition_variable ackCV;
bool all_acks_done(false);

/* Queue to hold events */
std::queue <struct DeviceEvent> evQueue;
std::mutex evQueue_lock;
std::condition_variable evQueue_cond;

/* Key event listener thread */
static void* KeyEventListener(void * /*obj*/)
{
    std::cout << "Starting key event listener thread!" << std::endl;
    vector<string> filenames;
    string input_directory = "/dev/input";

    DIR* directory = opendir(input_directory.c_str());
    if (!directory) {
        std::cerr << "Failed to open " << input_directory.c_str() << std::endl;
        return NULL;
    }

    struct dirent *entry = NULL;
    while ((entry = readdir(directory))) {
        if (strcmp(entry->d_name, ".") && strcmp(entry->d_name, "..")) {
            filenames.push_back(input_directory + "/" + entry->d_name);
        }
    }

    /* Keep polling for key events */
    vector<pollfd> fds;
    char device_name[80];
    for (size_t i = 0; i < filenames.size(); i++) {
        int fd = open(filenames[i].c_str(), O_RDONLY);
        if (fd < 0) {
            std::cerr << "Failed to open " << filenames[i].c_str()
                      << " for reading (" << strerror(errno) << ")" << std::endl;
            return NULL;
        }
        // Read the device name.
        if(ioctl(fd, EVIOCGNAME(sizeof(device_name) - 1), &device_name) < 1) {
          device_name[0] = '\0';
        }
        // Check if the device has EV_KEY events by
        // getting the bit field of available event types.
        unsigned long evbit = 0;
        ioctl(fd, EVIOCGBIT(0, sizeof(evbit)), &evbit);
        if (!(evbit & (1 << EV_KEY))) {
            /*std::cerr << " Discarding " << filenames[i].c_str() <<" (" \
                << device_name << "): does not report any EV_KEY events." << std::endl; */
            continue;
        }
        fds.push_back(pollfd{fd, POLLIN, 0});
        //std::cout << "Adding device " << filenames[i].c_str() << ": " << device_name << std::endl;
    }

    if (fds.empty()) {
        std::cerr << "No keyevents support detected, exiting." << std::endl;
        return NULL;
    }

    vector<vector<input_event>> events(fds.size());
    std::map<uint16_t, unsigned int> key_map;
    while (true) {
        poll(fds.data(), fds.size(), -1);
        for (size_t i = 0; i < fds.size(); i++) {
            if (fds[i].revents & POLLIN) {
                struct input_event event;
                if (read(fds[i].fd, &event, sizeof(event)) != sizeof(event)) {
                    std::cerr << "Failed to read an event." << std::endl;
                    return NULL;
                }
                if (event.type == EV_KEY ) {
                    events[i].push_back(event);
                }
                // A SYN_REPORT event signals the end of a report, process all accumulated events.
                if (event.type == EV_SYN && event.code == SYN_REPORT) {
                    for (vector<input_event>::iterator it = events[i].begin(); it != events[i].end(); it++) {
                        /*std::cout << " code: " << it->code << " value: " << it->value \
                                  << " time: " << it->input_event_sec << ',' << it->input_event_usec << std::endl;*/
                        if( it->value == 1){ //Upon the "key pressed" insert time into key map
                            key_map[it->code] = it->input_event_sec * SEC_TO_USEC + it->input_event_usec;
                        } else if ( it->value == 0 ) { //Upon the "key released" calculate time difference
                            unsigned int pressed = key_map[it->code];
                            unsigned int released = it->input_event_sec * SEC_TO_USEC + it->input_event_usec;
                            uint32_t duration = released - pressed;

                            // Convert key event to DeviceEvent
                            struct DeviceEvent dEvent;
                            dEvent.type = eDSMEvType::EVENT_TYPE_KEY;

                            if (KEY_VOLUMEDOWN == it->code)
                                dEvent.subtype = eDSMKeyEvent::KEY_VOLDN;
                            else if (KEY_VOLUMEUP == it->code)
                                dEvent.subtype = eDSMKeyEvent::KEY_VOLUP;
                            else if (KEY_POWER == it->code)
                                dEvent.subtype = eDSMKeyEvent::KEY_PWR;
                            else
                                dEvent.subtype = eDSMKeyEvent::KEY_INVALID;

                            if (PRESSTIMEOUT >= duration)
                                dEvent.value = eDSMKeyEventValue::KEY_PRESS;
                            else if (VERYLONGPRESSTIMEOUT >= duration)
                                dEvent.value = eDSMKeyEventValue::KEY_LONGPRESS;
                            else
                                dEvent.value = eDSMKeyEventValue::KEY_VERYLONGPRESS;

                            // Add to key event queue to inform main thread.
                            std::unique_lock<std::mutex> lock(evQueue_lock);
                            evQueue.push(dEvent);
                            evQueue_cond.notify_all();
                            key_map.erase(it->code); //after key is released delete it from the key_map
                        } else {
                            std::cerr << "Error, key repeat event."  << std::endl;
                        }
                    }
                    // Discard all processed events.
                    events[i].clear();
                }
            }
        }
    }
    return NULL;
}

/* Software Event Listener Thread */
static void * CustomEventListener(void * obj)
{
    std::cout << "Starting custom event listener thread!" << std::endl;
    int* sock_fds = (int*) obj;
    fd_set readfds;
    int highest_fd, addrlen;

    while(1)
    {
        /* Clear the fdset and add server socket to it*/
        FD_ZERO(&readfds);
        FD_SET(sock_fds[0], &readfds);
        highest_fd = sock_fds[0];

         /* Add valid child sockets to fdset and set highest_fd accordingly*/
        for ( int i = 1 ; i < MAX_CLIENTS+1 ; i++) {
            int sd = sock_fds[i];
            if(sd > 0)
                FD_SET( sd , &readfds);
            /* Set highest file descriptor number, select() need it */
            if(sd > highest_fd)
                highest_fd = sd;
        }
        /* Wait for an activity on one of the sockets */
        int activity = select( highest_fd + 1 , &readfds , NULL , NULL, NULL);
        if ((activity < 0) && (errno!=EINTR)) {
            std::cerr << "Error: select " << strerror(errno) << " highest_fd=" << highest_fd  << std::endl;
        }

        /* If activity on the server socket, then its an incoming connection */
        if (FD_ISSET(sock_fds[0], &readfds)) {
            struct sockaddr* addrp;
            int alen, new_socket;
            do {
                if ((new_socket = accept(sock_fds[0], (struct sockaddr *)&addrp, (socklen_t*)&alen)) < 0) {
                    std::cerr << "Error: accept " << strerror(errno) << std::endl;
                } else {
                    std::cout <<"New client connection for Event Socket, socket fd: " << new_socket  << std::endl;
                }
                //add new socket to array of sockets
                for (int i = 1; i < MAX_CLIENTS+1; i++) {
                    if( sock_fds[i] == 0 ) {
                        sock_fds[i] = new_socket;
                        break;
                    }
                }
            } while (new_socket < 0 && errno == EINTR);
        }
        /* Else if activity on some other client socket */
        for (int i = 1; i < MAX_CLIENTS+1; i++) {
            int sd = sock_fds[i];
            if (FD_ISSET( sd , &readfds)) {
                struct sDCMEventMsgData to_recv;
                int valread = recv(sd , (void *)&to_recv, sizeof(to_recv), 0);
                if (valread == 0) { /* Check if message is for socket closing */
                    std::cout <<"Client disconnected: " << sd << std::endl;
                    close(sd);
                    sock_fds[i] = 0;
                } else {
                    std::cout<<" Received custom event from client "<<sd<<std::endl;
                    // Convert custom event to DeviceEvent
                    struct DeviceEvent dEvent;
                    dEvent.type = eDSMEvType::EVENT_TYPE_CUSTOM;
                    dEvent.subtype = to_recv.event_subtype;
                    dEvent.value = to_recv.event_value;

                    // push custom event queue to inform main thread.
                    std::unique_lock<std::mutex> lock(evQueue_lock);
                    evQueue.push(dEvent);
                    evQueue_cond.notify_all();
                }
            }
        }
    }
}

/* Socket listener thread */
static void* ServerSockListener(void* obj)
{
    std::cerr << "Starting client listener thread! " << std::endl;
    int* sock_fds = (int*) obj;
    int active_clients_count = 0;
    int ack_count = 0;
    fd_set readfds;
    int highest_fd, addrlen;

    /* Handle clients */
    while(1)
    {
        /* Clear the fdset and add server socket to it*/
        FD_ZERO(&readfds);
        FD_SET(sock_fds[0], &readfds);
        highest_fd = sock_fds[0];

        /* Add valid child sockets to fdset and set highest_fd accordingly*/
        for ( int i = 1 ; i < MAX_CLIENTS+1 ; i++) {
            int sd = sock_fds[i];
            if(sd > 0)
                FD_SET( sd , &readfds);
            /* Set highest file descriptor number, select() need it */
            if(sd > highest_fd)
                highest_fd = sd;
        }
        /* Wait for an activity on one of the sockets */
        int activity = select( highest_fd + 1 , &readfds , NULL , NULL , NULL);
        if ((activity < 0) && (errno!=EINTR)) {
            std::cerr << "Error: select " << strerror(errno) << " highest_fd=" << highest_fd  << std::endl;
        }

        /* If activity on the server socket, then its an incoming connection */
        if (FD_ISSET(sock_fds[0], &readfds)) {
            struct sockaddr* addrp;
            int alen, new_socket;
            do {
                if ((new_socket = accept(sock_fds[0], (struct sockaddr *)&addrp, (socklen_t*)&alen)) < 0) {
                    std::cerr << "Error: accept " << strerror(errno) << std::endl;
                /*} else {
                    std::cout <<"New client connection, socket fd: " << new_socket  << std::endl;*/
                }
                //add new socket to array of sockets
                for (int i = 1; i < MAX_CLIENTS+1; i++) {
                    if( sock_fds[i] == 0 ) {
                        sock_fds[i] = new_socket;
                        ++active_clients_count;
                        break;
                    }
                }
            } while (new_socket < 0 && errno == EINTR);
        }
        /* Else if activity on some other client socket */
        for (int i = 1; i < MAX_CLIENTS+1; i++) {
            int sd = sock_fds[i];
            if (FD_ISSET( sd , &readfds)) {
                struct sDCMSockMsgData to_recv;
                int valread = recv( sd , (void *)&to_recv, sizeof(to_recv), 0);
                if (valread == 0) { /* Check if message is for socket closing */
                    std::cout <<"Client disconnected: " << sd << std::endl;
                    close(sd);
                    sock_fds[i] = 0;
                    clientsData[i]= {0};
                    --active_clients_count;
                } else if (to_recv.msg_type == C2S_REGISTER_CLIENT) {
                    snprintf(clientsData[i].name, MAX_NAME_LENGTH, "%s", to_recv.client_name);
                    clientsData[i].event_mask = to_recv.event_mask;
                    struct sDCMSockMsgData to_send;
                    to_send.msg_type = S2C_REGISTER_ACK;
                    std::cout << "New client registered: " << clientsData[i].name << " Mask: "
                              << std::bitset<8>(clientsData[i].event_mask) << std::endl;
                    if (send(sd , &to_send, sizeof(to_send), 0 ) == -1) {
                        std::cerr << "Error:send " << strerror(errno) << std::endl;
                    }
                } else if (to_recv.msg_type == C2S_TRANSITION_ACK_NOACT ||
                           to_recv.msg_type == C2S_TRANSITION_PROCESSED_SUCCESS ||
                           to_recv.msg_type == C2S_TRANSITION_PROCESSED_FAILURE) {
                    std::cout << "Received " << eDSMSockMsgType_map.at(to_recv.msg_type) <<
                                 " from client: " << sd << std::endl;
                    ack_count++;
                    if (ack_count == active_clients_count) {
                        ack_count = 0;
                        std::lock_guard<std::mutex> lock(ackMutex);
                        all_acks_done = true;
                        ackCV.notify_all();
                    }
                } else if (to_recv.msg_type == C2S_TRANSITION_ACK_ACT_PENDING) {
                    std::cout << "Received C2S_ACK_PENDING from client: " << sd << std::endl;
                    // Client to send PROCESSED_SUCCESS/PROCESSED_FAILURE later
                }
            }
        }
    }
}

int ServerSockInit(const char* sock_path)
{
    struct sockaddr_un server;
    memset(&server, 0, sizeof(server));
    server.sun_family = AF_UNIX;
    snprintf(server.sun_path, sizeof(server.sun_path), "%s", sock_path);

    if (mkdir("/tmp/dsmd", 0755) == -1) {
        std::cerr << "Error: " << strerror(errno) << std::endl;
    }

    umask(011); // changing permisions of sock path created
    /* Create Unix Socket */
    int sock_fd = socket(AF_UNIX, SOCK_STREAM | SOCK_CLOEXEC | SOCK_NONBLOCK, 0);

    if(sock_fd < 0) {
        std::cerr << "Error: failed to create " << sock_path <<" socket" << std::endl;
        return -1;
    }

    /* If this is a filesystem path, unlink first */
    unlink(server.sun_path);
    /* Set socket to allow multiple connections, a good habit */
    int n = 1;
    setsockopt(sock_fd, SOL_SOCKET, SO_REUSEADDR, &n, sizeof(n));

    /* Bind to the Local path*/
    int len = strlen(server.sun_path) + sizeof(server.sun_family);
    if (bind(sock_fd, (struct sockaddr *)&server, len) == -1) {
        std::cerr << "Error: Bind " << strerror(errno) << std::endl;
        return -1;
    }

    /* Listen on the socket, with 5 max connection requests queued */
    if (listen(sock_fd, 5) == -1) {
        std::cout << "Error: listen " << strerror(errno) << std::endl;
        return -1;
    }
    return sock_fd;
}

int main(int argc, char** argv) {
    /* Socket array to listen and accept the connections */
    int ack_sockets[MAX_CLIENTS+1] = {0};
    ack_sockets[0] = ServerSockInit(ACK_SOCK_PATH); // 0th position is always server.

    /* Socket array to manage custom events */
    int event_sockets[MAX_CLIENTS+1] = {0};
    event_sockets[0] = ServerSockInit(EVENT_SOCK_PATH);

    /* Create Threads
     * One for comunicating with clients
     * Second for listening key events
     * Third for receiving custom events
    */
    pthread_attr_t attr;
    if (!pthread_attr_init(&attr)) {
        pthread_attr_setschedpolicy(&attr, SCHED_BATCH);
        if (!pthread_attr_setdetachstate(&attr,
                                         PTHREAD_CREATE_DETACHED)) {
            pthread_t sock_listener, key_ev_listener, cust_ev_listener;
            if (pthread_create(&sock_listener, &attr, ServerSockListener, ack_sockets)) {
                std::cerr << "Error: sock_listener creation" << std::endl;
            }
            if (pthread_create(&key_ev_listener, &attr, KeyEventListener, NULL)) {
                std::cerr << "Error: key_ev_listener creation" << std::endl;
            }
            if (pthread_create(&cust_ev_listener, &attr, CustomEventListener, event_sockets)) {
                std::cerr << "Error: Custom ev_listener creation" << std::endl;
            }
        }
        pthread_attr_destroy(&attr);
    }

    /* Main Thread */
    std::cout << "Starting DSM Server main thread!" << std::endl;
    dsm = new DeviceStateManager();
    while(1) {
        /* Handle events */
        std::unique_lock<std::mutex> lock(evQueue_lock);
        evQueue_cond.wait(lock, [&] {return !evQueue.empty(); });
        struct DeviceEvent dEvent = evQueue.front();
        evQueue.pop();

        dsm->HandleEvent(dEvent);

        // Prepare broadcast message.
        struct sDCMSockMsgData to_send;
        to_send.current_state = dsm->GetCurrentState();
        to_send.next_state = dsm->GetNextState();
        to_send.event_type = dEvent.type;
        to_send.event_subtype = dEvent.subtype;
        to_send.event_value = dEvent.value;

        if (to_send.current_state == to_send.next_state) {
            to_send.msg_type = eDSMSockMsgType::S2C_EVENT_NOTIFY;
            // Send event notification message to registered clients.
            for ( int i = 1 ; i < MAX_CLIENTS+1 ; i++) {
                if(ack_sockets[i] > 0 &&
                   ((clientsData[i].event_mask & to_send.event_type) == to_send.event_type)) {
                    if (send(ack_sockets[i], &to_send, sizeof(to_send), 0 ) == -1) {
                        std::cerr << "Error: While sending to "<< ack_sockets[i]
                                  << " (" << strerror(errno) << ")" << std::endl;
                    }
                    std::cout << "Sending S2C_EVENT_NOTIFY to " << ack_sockets[i] << std::endl;
                }
            }
        } else { //state change
            // first send transition init message to all clients.
            to_send.msg_type = eDSMSockMsgType::S2C_TRANSITION_INIT_NOTIFY;
            std::cout << "Sending S2C_TRANSITION_INIT_NOTIFY to all clients. " << std::endl;
            for ( int i = 1 ; i < MAX_CLIENTS+1 ; i++) {
                if(ack_sockets[i] > 0) {
                    if (send(ack_sockets[i], &to_send, sizeof(to_send), 0 ) == -1) {
                        std::cerr << "Error: While sending to "<< ack_sockets[i]
                                  << " (" << strerror(errno) << ")" << std::endl;
                    }
                }
            }
            //Wait for timeout or acknowledgements from all clients
            std::unique_lock<std::mutex> lock(ackMutex);
            ackCV.wait_for(lock, std::chrono::milliseconds(ACK_WAIT_TIME_MS),
                      [&] { return all_acks_done; });
            if (all_acks_done) {
                 std::cout << "Timer interrupted.\n";
                 all_acks_done = false;
            } else {
                 std::cout << "Timer timed out.\n";
            }

            dsm->HandleAck();

            // Send transition complete message to all clients.
            to_send.current_state = dsm->GetCurrentState();
            to_send.next_state = dsm->GetNextState();
            to_send.msg_type = S2C_TRANSITION_COMPLETE_NOTIFY;
            for ( int i = 1 ; i < MAX_CLIENTS+1 ; i++) {
                if(ack_sockets[i] > 0) {
                    if (send(ack_sockets[i], &to_send, sizeof(to_send), 0 ) == -1) {
                        std::cerr << "Error: While sending to "<< ack_sockets[i]
                                  << " (" << strerror(errno) << ")" << std::endl;
                    }
                }
            }
        }
    }
    return 0;
}

/*
* Copyright (c) 2023 Qualcomm Innovation Center, Inc. All rights reserved.
* SPDX-License-Identifier: BSD-3-Clause-Clear
*/

#include <stdint.h>
#include <DSMEnums.h>

#ifdef __cplusplus
extern "C" {
#endif

#define ACK_SOCK_PATH "/tmp/dsmd/dsm.ack"
#define EVENT_SOCK_PATH "/tmp/dsmd/dsm.evnt"
#define MAX_CLIENTS 30
#define MAX_RECONNECTIONS 10
#define MAX_NAME_LENGTH 64

/* Structure for passing messages b/w client and server. To conveniently
   pass massages, datatype of subtype and value are kept as int. While
   consuming the event client is expected to cast them to appropriate
   enums defined in DSMEnums.h based on the event type*/
struct sDCMSockMsgData {
    enum eDSMSockMsgType msg_type;
    enum eDSMState current_state;
    enum eDSMState next_state;
    enum eDSMEvType event_type;
    int  event_subtype;
    int  event_value;
    uint32_t event_mask;
    char client_name [MAX_NAME_LENGTH];
};

/* Structure for passing custom events from client to server */
struct sDCMEventMsgData {
    enum eDSMEvType event_type;
    int  event_subtype;
    int  event_value;
};

/* Declare callback handler function type */
typedef int (*CALLBACK_FUNCTION)(struct sDCMSockMsgData);

/* Function to register the callback function to be triggered */
int DSMRegisterClient(char[], CALLBACK_FUNCTION, uint32_t);

/* Structure to hold client information like callback function, event types intended to get notified for */
struct sDSMClientData {
    char name[MAX_NAME_LENGTH];
    CALLBACK_FUNCTION callback_function;
    uint32_t event_mask;
};

/*
   Function to send acknowledgement from client to server during state transitions
   C2S_TRANSITION_ACK_NOACT if no action required at client side
   C2S_TRANSITION_ACK_ACT_PENDING if client intend to perform an action during transition
   C2S_TRANSITION_PROCESSED_SUCCESS after sucessfully performing an action
   C2S_TRANSITION_PROCESSED_FAILURE if unable to perform intended action
*/
void DSMSendTransitionAck(struct sDCMSockMsgData msg_data);

/*
   Function to send custom events from client to server
   For valid custom events refer to enum eDSMCustomEvent in server/include/Enums.h

*/
void DSMSendCustomEvent(struct sDCMEventMsgData custom_event);

#ifdef __cplusplus
}
#endif

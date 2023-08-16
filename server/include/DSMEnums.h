/*
* Copyright (c) 2023 Qualcomm Innovation Center, Inc. All rights reserved.
* SPDX-License-Identifier: BSD-3-Clause-Clear
*/

#ifndef DSM_ENUMS_H_
#define DSM_ENUMS_H_

/* Declare states that DSM framework can support */
enum eDSMState {
    ST_ONBOOT = 0,
    ST_IDLE,
    ST_BTDISC,
    ST_PWROFF,
    ST_WIFION,
    ST_PAIRED,
    ST_IGNORED,
    ST_MAX
};

/* Declare message types passed among DSM server and clients via socket */
enum eDSMSockMsgType {
    C2S_REGISTER_CLIENT = 0,
    S2C_REGISTER_ACK,
    S2C_EVENT_NOTIFY,
    S2C_TRANSITION_INIT_NOTIFY,
    C2S_TRANSITION_ACK_NOACT,
    C2S_TRANSITION_ACK_ACT_PENDING,
    C2S_TRANSITION_PROCESSED_SUCCESS,
    C2S_TRANSITION_PROCESSED_FAILURE,
    S2C_TRANSITION_COMPLETE_NOTIFY,
    DSM_SOCK_MSG_MAX
};

/* Declare event types that DSM framework can support */
enum eDSMEvType {
    DSM_EVENT_TYPE_KEY = 0,
    DSM_EVENT_TYPE_BATTERY,
    DSM_EVENT_TYPE_PROXIMITY,
    DSM_EVENT_TYPE_THERMAL,
    DSM_EVENT_TYPE_TIMER,
    DSM_EVENT_TYPE_CUSTOM,
    DSM_EVENT_TYPE_INVALID
};

/* Declare supported key events */
enum eDSMKeyEvent {
    KEY_VOLDN = 0,
    KEY_VOLUP,
    KEY_PWR,
    KEY_INVALID
};

/* Declare supported key values */
enum eDSMKeyEventValue {
    KEY_PRESS = 0,
    KEY_LONGPRESS,
    KEY_VERYLONGPRESS
};

/* Declare supported battery events */
enum eDSMBattEvent {
    BATTERY_LOW = 0,
    BATTERY_HIGH,
    BATTERY_INVALID
};

/* Declare supported proximity events */
enum eDSMProxEvent {
    PROXIMITY_NEAR = 0,
    PROXIMITY_FAR,
    PROXIMITY_INVALID
};

#endif /* DSM_ENUMS_H_ */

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
    ST_WIFION,
    ST_PAIRED,
    ST_USRPRES,
    ST_USRAUTH,
    ST_STREAMING,
    ST_PWROFF,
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
    EVENT_TYPE_NONE = 0u,
    EVENT_TYPE_KEY = 1u << 0,
    EVENT_TYPE_BATTERY = 1u << 1,
    EVENT_TYPE_THERMAL = 1u << 2,
    EVENT_TYPE_CUSTOM = 1u << 3,
    EVENT_TYPE_ALL = ~(1u << 4)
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

/* Declare supported custom software events */
enum eDSMCustomEvent {
    CUSTOM_EV_BTON = 0,
    CUSTOM_EV_BTOFF,
    CUSTOM_EV_WIFI_CONN,
    CUSTOM_EV_WIFI_DISCONN,
    CUSTOM_EV_PROXMITY,
    CUSTOM_EV_USRPRES_MISSING,
    CUSTOM_EV_USRAUTH,
    CUSTOM_EV_USRAUTH_FAILED,
    CUSTOM_EV_USECASE_START,
    CUSTOM_EV_USECASE_END,
    CUSTOM_EV_INACTIVITY,
    CUSTOM_EV_TIMEOUT,
    CUSTOM_EV_INVALID
};

/* Declare supported battery events */
enum eDSMBattEvent {
    BATTERY_LOW = 0,
    BATTERY_HIGH,
    BATTERY_INVALID
};

/* Declare supported thermal events */
enum eDSMProxEvent {
    THERMAL_HIGH = 0,
    THERMAL_LOW,
    THERMAL_INVALID
};

#endif /* DSM_ENUMS_H_ */

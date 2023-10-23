/*
* Copyright (c) 2023 Qualcomm Innovation Center, Inc. All rights reserved.
* SPDX-License-Identifier: BSD-3-Clause-Clear
*/

#ifndef _DEVICE_STATE_MANAGER_H
#define _DEVICE_STATE_MANAGER_H

#include <unordered_map>

#include "DeviceState.h"
#include "DeviceStateTransition.h"
#include "DSMEnums.h"

typedef std::unordered_map<std::string, enum eDSMEvType> EventTypeMap;
const EventTypeMap eDSMEvType_map = {
    {"KEY",     eDSMEvType::EVENT_TYPE_KEY},
    {"BATTERY", eDSMEvType::EVENT_TYPE_BATTERY},
    {"THERMAL", eDSMEvType::EVENT_TYPE_THERMAL},
    {"CUSTOM",  eDSMEvType::EVENT_TYPE_CUSTOM},
    {"ALL",     eDSMEvType::EVENT_TYPE_ALL},
    {"NONE",    eDSMEvType::EVENT_TYPE_NONE},
};

typedef std::unordered_map<std::string, enum eDSMKeyEvent> KeyEventMap;
const KeyEventMap eDSMKeyEvent_map = {
    {"PWR",   eDSMKeyEvent::KEY_PWR},
    {"VOLUP", eDSMKeyEvent::KEY_VOLUP},
    {"VOLDN", eDSMKeyEvent::KEY_VOLDN},
    {"INVALID", eDSMKeyEvent::KEY_INVALID},
};

typedef std::unordered_map<std::string, enum eDSMKeyEventValue> KeyEventValueMap;
const KeyEventValueMap eDSMKeyEventValue_map = {
    {"PRESS",   eDSMKeyEventValue::KEY_PRESS},
    {"LONGPRESS", eDSMKeyEventValue::KEY_LONGPRESS},
    {"VERYLONGPRESS", eDSMKeyEventValue::KEY_VERYLONGPRESS},
};

typedef std::unordered_map<std::string, enum eDSMCustomEvent> CustomEventMap;
const CustomEventMap eDSMCustomEvent_map = {
    { "WIFI_CONN", eDSMCustomEvent::CUSTOM_WIFI_CONN},
    { "WIFI_DISCONN", eDSMCustomEvent::CUSTOM_WIFI_DISCONN},
    { "WIFI_CONN_FAILED", eDSMCustomEvent::CUSTOM_WIFI_CONN_FAILED},
    { "PROXIMITY", eDSMCustomEvent::CUSTOM_PROXIMITY},
    { "USR_MISSING", eDSMCustomEvent::CUSTOM_USR_MISSING},
    { "USRAUTH", eDSMCustomEvent::CUSTOM_USRAUTH},
    { "USRAUTH_FAILED", eDSMCustomEvent::CUSTOM_USRAUTH_FAILED},
    { "USECASE_START", eDSMCustomEvent::CUSTOM_USECASE_START},
    { "USECASE_END", eDSMCustomEvent::CUSTOM_USECASE_END},
    { "INACTIVITY", eDSMCustomEvent::CUSTOM_INACTIVITY},
    { "TIMEOUT", eDSMCustomEvent::CUSTOM_TIMEOUT},
    { "INVALID", eDSMCustomEvent::CUSTOM_INVALID},
};

struct sDSMkEvInfo {
    enum eDSMKeyEvent key;
    unsigned int duration;
};

// structure to hold key event data passed
struct sDSMKeyEvent : public DeviceEvent
{
    eDSMKeyEvent eventName;
    eDSMKeyEventValue eventValue;
};

std::string PrintEvent(const DeviceEvent e);

// the state machine class
class DeviceStateManager
{
public:
    DeviceStateManager();
    enum eDSMState GetCurrentState() { return _currentState; }
    enum eDSMState GetNextState(){ return _nextState; }
    void HandleEvent(const DeviceEvent event);
    void HandleAck();
private:
    enum eDSMState _currentState;
    enum eDSMState _nextState;
    bool _eventGenerated;
    DeviceEvent _eventData;

    void SetCurrentState(const enum eDSMState newState) { _currentState = newState; }
    void SetNextState(const enum eDSMState newState) { _nextState = newState; }
    void StateEngine(void);

    // state and transition maps
    typedef std::unordered_map<eDSMState, DeviceState*> StateMap;
    typedef std::unordered_map<string, StateTransition*> TransitionMap;
    StateMap _stateMap;
    TransitionMap _transitionMap;
    void SetStateMap(void);
    void SetTransMap(void);
};
#endif // _DEVICE_STATE_MANAGER_H

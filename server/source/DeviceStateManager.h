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
    {"KEY",       eDSMEvType::DSM_EVENT_TYPE_KEY},
    {"BATTERY",   eDSMEvType::DSM_EVENT_TYPE_BATTERY},
    {"PROXIMITY", eDSMEvType::DSM_EVENT_TYPE_PROXIMITY},
    {"THERMAL",   eDSMEvType::DSM_EVENT_TYPE_THERMAL},
    {"CUSTOM",    eDSMEvType::DSM_EVENT_TYPE_CUSTOM},
    {"TIMER",     eDSMEvType::DSM_EVENT_TYPE_TIMER},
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
    typedef std::unordered_map<string, StateTransition*> TransitonMap;
    StateMap _stateMap;
    TransitonMap _transitonMap;
    void SetStateMap(void);
    void SetTransMap(void);
};
#endif // _DEVICE_STATE_MANAGER_H

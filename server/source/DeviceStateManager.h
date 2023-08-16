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

const std::unordered_map<std::string, enum eDSMEvType> eDSMEvType_map = {
    {"EV_TYPE_KEY",   eDSMEvType::DSM_EVENT_TYPE_KEY},
    {"EV_TYPE_BATTERY", eDSMEvType::DSM_EVENT_TYPE_BATTERY},
    {"EV_TYPE_PROXIMITY", eDSMEvType::DSM_EVENT_TYPE_PROXIMITY},
    {"EV_TYPE_THERMAL", eDSMEvType::DSM_EVENT_TYPE_THERMAL},
    {"EV_TYPE_", eDSMEvType::DSM_EVENT_TYPE_TIMER},
    {"EV_TYPE_TIMER", eDSMEvType::DSM_EVENT_TYPE_TIMER},
};

const std::unordered_map<std::string, enum eDSMKeyEvent> eDSMKeyEvent_map = {
    {"EV_KEY_PWR",   eDSMKeyEvent::KEY_PWR},
    {"EV_KEY_VOLUP", eDSMKeyEvent::KEY_VOLUP},
    {"EV_KEY_VOLDN", eDSMKeyEvent::KEY_VOLDN},
    {"EV_KEY_INVALID", eDSMKeyEvent::KEY_INVALID},
};

const std::unordered_map<std::string, enum eDSMKeyEventValue> eDSMKeyEventValue_map = {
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

// the state machine class
class DeviceStateManager
{
public:
    DeviceStateManager();
    enum eDSMState GetCurrentState() { return _currentState; }
    void HandleEvent(DeviceEvent event);

private:
    enum eDSMState _currentState;
    enum eDSMState _newState;
    bool _eventGenerated;
    DeviceEvent _eventData;
    void OnEvent(enum eDSMState newState, const DeviceEvent newEvent);
    void SetCurrentState(enum eDSMState newState) { _currentState = newState; }

    void StateEngine(void);
    void StateEngine(const DeviceState*);

    // state and transition maps
    typedef std::unordered_map<eDSMState, DeviceState*> StateMap;
    typedef std::unordered_map<string, StateTransition*> TransitonMap;
    StateMap _stateMap;
    TransitonMap _transitonMap;
    void SetStateMap(void);
    void SetTransMap(void);
};
#endif // _DEVICE_STATE_MANAGER_H

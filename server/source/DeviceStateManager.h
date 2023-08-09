/*
* Copyright (c) 2023 Qualcomm Innovation Center, Inc. All rights reserved.
* SPDX-License-Identifier: BSD-3-Clause-Clear
*/

#ifndef _DEVICE_STATE_MANAGER_H
#define _DEVICE_STATE_MANAGER_H

#include <unordered_map>

#include "DeviceState.h"
#include "DSMEnums.h"

/* Maps to convert enums into strings for code usage.
   Ensure parity with enums defined in DSMEnums.h included above */
const std::unordered_map<std::string, enum eDSMState> eStates_map = {
    {"ST_IDLE",   eDSMState::ST_IDLE},
    {"ST_BTDISC", eDSMState::ST_BTDISC},
    {"ST_PWROFF", eDSMState::ST_PWROFF},
    {"ST_ONBOOT", eDSMState::ST_ONBOOT},
};

const std::unordered_map<std::string, enum eDSMEvType> eEvTypes_map = {
    {"EV_TYPE_KEY",   eDSMEvType::DSM_EVENT_TYPE_KEY},
    {"EV_TYPE_BATTERY", eDSMEvType::DSM_EVENT_TYPE_BATTERY},
    {"EV_TYPE_PROXIMITY", eDSMEvType::DSM_EVENT_TYPE_PROXIMITY},
    {"EV_TYPE_THERMAL", eDSMEvType::DSM_EVENT_TYPE_THERMAL},
    {"EV_TYPE_", eDSMEvType::DSM_EVENT_TYPE_TIMER},
    {"EV_TYPE_TIMER", eDSMEvType::DSM_EVENT_TYPE_TIMER},
};

const std::unordered_map<std::string, enum eDSMKeyEvent> eKeyEvents_map = {
    {"EV_KEY_PWR",   eDSMKeyEvent::KEY_PWR},
    {"EV_KEY_VOLUP", eDSMKeyEvent::KEY_VOLUP},
    {"EV_KEY_VOLDN", eDSMKeyEvent::KEY_VOLDN},
    {"EV_KEY_INVALID", eDSMKeyEvent::KEY_INVALID},
};

struct sDSMkEvInfo {
    enum eDSMKeyEvent key;
    unsigned int duration;
};

// structure to hold key event data passed
struct sDSMKeyEventData : public EventData
{
public:
    static const eDSMEvType eventType = eDSMEvType::DSM_EVENT_TYPE_KEY;
    eDSMKeyEvent eventName;
    eDSMKeyEventValue eventValue;
};

// the state machine class
class DeviceStateManager
{
public:
    DeviceStateManager(enum eDSMState initialState = eDSMState::ST_ONBOOT);
    enum eDSMState GetCurrentState() { return _currentState; }
    void HandleKeyEvent(sDSMKeyEventData*);

private:
    enum eDSMState _currentState;
    enum eDSMState _newState;
    bool _eventGenerated;
    const EventData* _pEventData;
    void OnEvent(enum eDSMState newState, const EventData* pData = nullptr);
    void SetCurrentState(enum eDSMState newState) { _currentState = newState; }

    void StateEngine(void);
    void StateEngine(const DeviceState*);

    // state and transition map pointers
    const DeviceState* pStateMap;
    const DeviceTransition* pTransitonMap;
    const DeviceState* GetStateMap();
    const DeviceTransition* GetTransMap();
};
#endif // _DEVICE_STATE_MANAGER_H

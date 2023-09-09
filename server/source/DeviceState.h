/*
* Copyright (c) 2023 Qualcomm Innovation Center, Inc. All rights reserved.
* SPDX-License-Identifier: BSD-3-Clause-Clear
*/

#ifndef _DEVICE_STATE_H
#define _DEVICE_STATE_H

#include <unordered_map>
#include <string>

using namespace std;

#include "DSMEnums.h"

/* Maps to convert enums into strings for code usage.
   Ensure parity with enums defined in DSMEnums.h included above */
typedef std::unordered_map<std::string, enum eDSMState> StateNameMap;
const StateNameMap eDSMState_map = {
    {"ST_IDLE",   eDSMState::ST_IDLE},
    {"ST_BTDISC", eDSMState::ST_BTDISC},
    {"ST_PWROFF", eDSMState::ST_PWROFF},
    {"ST_WIFION", eDSMState::ST_WIFION},
    {"ST_PAIRED", eDSMState::ST_PAIRED},
    {"ST_USRPRES", eDSMState::ST_USRPRES},
    {"ST_USRAUTH", eDSMState::ST_USRAUTH},
    {"ST_STREAMING", eDSMState::ST_STREAMING},
    {"ST_ONBOOT", eDSMState::ST_ONBOOT},
    {"ST_IGNORED", eDSMState::ST_IGNORED},
};

/* To conveniently pass msgs between server and clients, datatypes
   of subtype and value are kept as int. Consumers of the event are
   expected to cast them to appropriate enums defined in DSMEnums.h */
struct DeviceEvent
{
    eDSMEvType type;
    int subtype;
    int value;
};

class DeviceState
{
public:
    DeviceState();
    DeviceState(enum eDSMState state);
    DeviceState(enum eDSMState state, std::string entry, std::string exit, std::string event);
    void InvokeEventAction(const DeviceEvent) const;
    void InvokeEntryAction(const DeviceEvent) const;
    void InvokeExitAction() const;
private:
    enum eDSMState _stateName;
    std::string _entryFunc;
    std::string _exitFunc;
    std::string _eventFunc;
};

#endif //_DEVICE_STATE_H

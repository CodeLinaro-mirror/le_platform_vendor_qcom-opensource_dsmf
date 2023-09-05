/*
* Copyright (c) 2023 Qualcomm Innovation Center, Inc. All rights reserved.
* SPDX-License-Identifier: BSD-3-Clause-Clear
*/

#include <assert.h>
#include <iostream>

#include "DeviceState.h"

DeviceState::DeviceState(enum eDSMState state, std::string entry, std::string exit, std::string event) :
    _stateName(state),
    _entryFunc(entry),
    _exitFunc(exit),
    _eventFunc(event)
{
   // get state name from map.
   for (StateNameMap::const_iterator it = eDSMState_map.begin(); it != eDSMState_map.end(); ++it) {
       if (it->second == _stateName) {
           cout << "New State Name: " << it->first
                << " entryFunc: " << _entryFunc
                << " exitFunc: " << _exitFunc
                << " evnetFunc: " << _eventFunc << endl;
           break;
       }
   }
}

DeviceState::DeviceState(enum eDSMState state): DeviceState(state, "", "", "") {
}

DeviceState::DeviceState(): DeviceState(eDSMState::ST_IGNORED, "", "", "") {
}

void DeviceState::InvokeEventAction(const DeviceEvent data) const
{
    // get state name from map.
    for (StateNameMap::const_iterator it = eDSMState_map.begin(); it != eDSMState_map.end(); ++it) {
       if (it->second == _stateName) {
           cout << "InvokeEventAction for State: " << it->first << endl;
           break;
       }
    }
};

void DeviceState::InvokeEntryAction(const DeviceEvent data) const
{
    // get state name from map.
    for (StateNameMap::const_iterator it = eDSMState_map.begin(); it != eDSMState_map.end(); ++it) {
       if (it->second == _stateName) {
           cout << "InvokeEntryAction for State: " << it->first << endl;
           break;
       }
    }
};

void DeviceState::InvokeExitAction() const
{
    // get state name from map.
    for (StateNameMap::const_iterator it = eDSMState_map.begin(); it != eDSMState_map.end(); ++it) {
       if (it->second == _stateName) {
           cout << "InvokeExitAction for State: " << it->first << endl;
           break;
       }
    }
};

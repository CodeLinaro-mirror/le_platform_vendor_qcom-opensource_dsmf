/*
* Copyright (c) 2023 Qualcomm Innovation Center, Inc. All rights reserved.
* SPDX-License-Identifier: BSD-3-Clause-Clear
*/

#include <assert.h>
#include <iostream>

#include "DeviceState.h"

DeviceState::DeviceState(enum eDSMState state, std::string entry, std::string exit) :
    _stateName(state),
    _entryFunc(entry),
    _exitFunc(exit)
{
    cout << "Created State with Name: " << int(_stateName) <<
            " entryFunc: " << _entryFunc << " exitFunc: " << _exitFunc << endl;
}


DeviceState::DeviceState(enum eDSMState state): DeviceState(state, "", "") {
}

DeviceState::DeviceState(): DeviceState(eDSMState::ST_IGNORED, "", "") {
}

void DeviceState::InvokeStateAction(const EventData* data) const
{
    cout << "DeviceState::InvokeStateAction" << endl;
};
void DeviceState::InvokeEntryAction(const EventData* data) const
{
    cout << "DeviceState::InvokeEntryAction" << endl;
};
void DeviceState::InvokeExitAction() const
{
    cout << "DeviceState::InvokeExitAction" << endl;
};


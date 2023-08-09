/*
* Copyright (c) 2023 Qualcomm Innovation Center, Inc. All rights reserved.
* SPDX-License-Identifier: BSD-3-Clause-Clear
*/

#ifndef _DEVICE_STATE_H
#define _DEVICE_STATE_H

#include <string>

#include "DSMEnums.h"

using namespace std;

class EventData
{
public:
    virtual ~EventData() {}
};

class DeviceTransition
{
public:
    std::string name;
    std::string from;
    std::string to;
    std::string trigger;
};

class DeviceState
{
public:
    DeviceState();
    DeviceState(enum eDSMState state);
    DeviceState(enum eDSMState state, std::string entry, std::string exit);
    void InvokeStateAction(const EventData*) const;
    void InvokeEntryAction(const EventData*) const;
    void InvokeExitAction() const;
private:
    enum eDSMState _stateName;
    std::string _entryFunc;
    std::string _exitFunc;
};

#endif //_DEVICE_STATE_H

/*
* Copyright (c) 2023 Qualcomm Innovation Center, Inc. All rights reserved.
* SPDX-License-Identifier: BSD-3-Clause-Clear
*/

#ifndef _DEVICE_STATE_TRANSITION_H
#define _DEVICE_STATE_TRANSITION_H

#include <string>

#include "DSMEnums.h"
#include "DeviceState.h"

using namespace std;

class StateTransition
{
public:
    StateTransition();
    StateTransition(std::string name, enum eDSMState from, enum eDSMState to, DeviceEvent event);
    enum eDSMState GetFromState() { return _from; }
    enum eDSMState GetToState(){ return _to; }
    DeviceEvent GetTrigger() {return _trigger; }
private:
    std::string _transitionName;
    enum eDSMState _from;
    enum eDSMState _to;
    DeviceEvent _trigger;
};

#endif //_DEVICE_STATE_TRANSITION_H

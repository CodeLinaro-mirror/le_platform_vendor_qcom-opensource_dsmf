/*
* Copyright (c) 2023 Qualcomm Innovation Center, Inc. All rights reserved.
* SPDX-License-Identifier: BSD-3-Clause-Clear
*/

#include <assert.h>
#include <iostream>

#include "DeviceStateTransition.h"

StateTransition::StateTransition(std::string name, enum eDSMState from, enum eDSMState to, DeviceEvent event) :
    _transitionName(name),
    _from(from),
    _to(to),
    _trigger(event)
{
    // get state names from map.
    std::string fname = "";
    std::string tname = "";
    for (StateNameMap::const_iterator it = eDSMState_map.begin(); it != eDSMState_map.end(); ++it) {
        if (it->second == _from) {
            fname = it->first;
        }
        if (it->second == _to) {
            tname = it->first;
        }
    }
    cout << "New Transition Name: " << _transitionName <<
            " From: " << fname << " To: " << tname << endl;
}

StateTransition::StateTransition(): StateTransition("", eDSMState::ST_IGNORED, eDSMState::ST_IGNORED, {}) {
}

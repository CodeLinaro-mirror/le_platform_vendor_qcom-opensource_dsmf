/*
* Copyright (c) 2023 Qualcomm Innovation Center, Inc. All rights reserved.
* SPDX-License-Identifier: BSD-3-Clause-Clear
*/

#include <assert.h>
#include <fstream>
#include <iostream>

#include <json/json.h>

#include "DeviceStateManager.h"

using namespace std;

DeviceStateManager::DeviceStateManager(enum eDSMState initialState) :
    _currentState(initialState),
    _eventGenerated(false),
    _pEventData(nullptr)
{
    cout << "DeviceStateManager constructor" << endl;
    cout << "_currentState" << int(_currentState) << endl;
    cout << "_eventGenerated" << bool(_eventGenerated) << endl;
    pStateMap = GetStateMap();
    pTransitonMap = GetTransMap();
}

// Read states from json file
const DeviceState* DeviceStateManager::GetStateMap()
{
    std::ifstream map_file("/etc/dsmf/configs/states.json");
    if (!map_file.is_open()) {
        std::cout << "Unable to open states.json" << std::endl;
        return nullptr;
    }
    Json::CharReaderBuilder builder;
    builder["collectComments"] = true;
    Json::Value root;
    JSONCPP_STRING errs;

    if (!Json::parseFromStream(builder, map_file, &root, &errs)) {
        std::cout << "GetStatesMap " << errs << std::endl;
        return nullptr;
    }
    // valid file. read info.
    const Json::Value states = root["states"];
    assert(states.size() < eDSMState::ST_MAX);
    DeviceState* s_data = new DeviceState();

    for (int i = 0; i < states.size(); i++) {
        eDSMState eState = eStates_map.at(states[i]["name"].asString());
        std::string entryFunc = states[i]["onEntry"].asString();
        std::string exitFunc  = states[i]["onExit"].asString();
        DeviceState* newState = new DeviceState(eState, entryFunc, exitFunc);
    }
    return s_data;
}
// Read transitions from json file
const DeviceTransition* DeviceStateManager::GetTransMap()
{
    std::ifstream map_file("/etc/dsmf/configs/transitions.json");
    if (!map_file.is_open()) {
        std::cout << "Unable to open transitions.json" << std::endl;
        return nullptr;
    }
    Json::CharReaderBuilder builder;
    builder["collectComments"] = true;
    Json::Value root;
    JSONCPP_STRING errs;

    if (!Json::parseFromStream(builder, map_file, &root, &errs)) {
        std::cout << "GetTransMap " << errs << std::endl;
        return nullptr;
    }
    // valid file. read info.
    const Json::Value transitions = root["transitions"];
    DeviceTransition* t_data = new DeviceTransition[transitions.size()];
    for (unsigned int i = 0; i < transitions.size(); i++) {
        t_data[i].name   = transitions[i]["name"].asString();
        t_data[i].from = transitions[i]["from"].asString();
        t_data[i].to = transitions[i]["to"].asString();
        t_data[i].trigger = transitions[i]["trigger"].asString();
    }
    return t_data;
}
// the state engine executes the state machine states
void DeviceStateManager::StateEngine(void)
{
    const DeviceState* pStateMap = GetStateMap();
    if (pStateMap != nullptr)
            StateEngine(pStateMap);
}

void DeviceStateManager::StateEngine(const DeviceState* pStateMap)
{
    const EventData* pDataTemp = nullptr;

    // While events are being generated keep executing states
    while (_eventGenerated)
    {
        // Error check that the new state is valid before proceeding
        assert(_newState < eDSMState::ST_MAX);

        // Get the pointers from the state map
        const DeviceState* currentState = &pStateMap[_currentState];
        const DeviceState* newState = &pStateMap[_newState];

        // Copy of event data pointer
        pDataTemp = _pEventData;

        // Event data used up, reset the pointer
        _pEventData = nullptr;

        // Event used up, reset the flag
        _eventGenerated = false;

        // Transitioning to a new state?
        if (_newState != _currentState)
        {
            // Execute the state exit action on current state before switching to new state
            currentState->InvokeExitAction();

            // Execute the state entry action on the new state
            newState->InvokeEntryAction(pDataTemp);

            // Ensure exit/entry actions didn't call InternalEvent by accident
            assert(_eventGenerated == false);
        }

        // Switch to the new current state
        SetCurrentState(_newState);

        // Execute the state action passing in event data
        const DeviceState* newCurrentState = &pStateMap[_currentState];
        assert(newCurrentState != nullptr);
        newCurrentState->InvokeStateAction(pDataTemp);
        // If event data was used, then delete it
        if (pDataTemp)
        {
            delete pDataTemp;
            pDataTemp = nullptr;
        }
    }
}

// Handle external key events
void DeviceStateManager::HandleKeyEvent(sDSMKeyEventData* pData)
{
    enum eDSMState currentState = DeviceStateManager::GetCurrentState();
    enum eDSMState nextState = DeviceStateManager::GetCurrentState();
    DeviceStateManager::OnEvent(currentState, pData);
}

// called once per event.
// Can start the state machine execution.
void DeviceStateManager::OnEvent(eDSMState newState, const EventData* pData)
{
    cout << "DeviceStateManager::OnEvent in state " << int(newState) << endl;

    // if we are supposed to ignore this state
    if (newState == eDSMState::ST_IGNORED) {
        // just delete the event data, if any
        if (pData)
            delete pData;
    }
    else {
        // execute the state engine
        if (pData == nullptr)
            pData = new EventData();

        _pEventData = pData;
        _eventGenerated = true;
        _newState = newState;
        StateEngine();
    }
}

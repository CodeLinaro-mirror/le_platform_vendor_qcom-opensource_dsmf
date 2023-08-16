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

DeviceStateManager::DeviceStateManager() :
    _eventGenerated(false)
{
    SetStateMap();
    SetTransMap();
    if (_currentState >= eDSMState::ST_MAX)
        _currentState = eDSMState::ST_ONBOOT;

    for (StateNameMap::const_iterator it = eDSMState_map.begin(); it != eDSMState_map.end(); ++it) {
        if (it->second == _currentState) {
            cout << "DeviceStateManager started with initial state"
                 << it->first << endl;
            break;
        }
   }
}

// Read states from json file
void DeviceStateManager::SetStateMap(void)
{
    std::ifstream map_file("/etc/dsmf/configs/states.json");
    if (!map_file.is_open()) {
        std::cout << "Unable to open states.json" << std::endl;
        return;
    }
    Json::CharReaderBuilder builder;
    builder["collectComments"] = true;
    Json::Value root;
    JSONCPP_STRING errs;

    if (!Json::parseFromStream(builder, map_file, &root, &errs)) {
        std::cout << "SetStatesMap: " << errs << std::endl;
        return;
    }
    // valid file. read info.
    const Json::Value states = root["states"];
    assert(states.size() < eDSMState::ST_MAX);

    for (int i = 0; i < states.size(); i++) {
        eDSMState eState = eDSMState_map.at(states[i]["name"].asString());
        std::string entryFunc = states[i]["onEntry"].asString();
        std::string exitFunc  = states[i]["onExit"].asString();
        std::string eventFunc  = states[i]["onEvent"].asString();
        DeviceState* newState = new DeviceState(eState, entryFunc, exitFunc, eventFunc);
        _stateMap.insert(std::make_pair(eState, newState));
    }
}

// Read transitions from json file
void DeviceStateManager::SetTransMap(void)
{
    std::ifstream map_file("/etc/dsmf/configs/transitions.json");
    if (!map_file.is_open()) {
        std::cout << "Unable to open transitions.json" << std::endl;
        return;
    }
    Json::CharReaderBuilder builder;
    builder["collectComments"] = true;
    Json::Value root;
    JSONCPP_STRING errs;

    if (!Json::parseFromStream(builder, map_file, &root, &errs)) {
        std::cout << "SetTransMap " << errs << std::endl;
        return;
    }
    // valid file. read info.
    const Json::Value transitions = root["transitions"];

    for (unsigned int i = 0; i < transitions.size(); i++) {
        std::string transitionName = transitions[i]["name"].asString();
        eDSMState from = eDSMState_map.at(transitions[i]["from"].asString());
        eDSMState to = eDSMState_map.at(transitions[i]["to"].asString());
        DeviceEvent trigger = {};
        StateTransition* newTransition = new StateTransition(transitionName, from, to, trigger);
        _transitonMap.insert(std::make_pair(transitionName, newTransition));
    }

    // Update initial state as set in transitions map.
    _currentState = eDSMState_map.at(root["initialState"].asString());
}

// the state engine executes the state machine states
void DeviceStateManager::StateEngine(void)
{
    if (_stateMap.empty())
        return;

    // While events are being generated keep executing states
    while (_eventGenerated)
    {
        // Error check that the new state is valid before proceeding
        assert(_newState < eDSMState::ST_MAX);

        // Event used up, reset the flag
        _eventGenerated = false;

        // Transitioning to a new state?
        if (_newState != _currentState)
        {
            // Get state objects from the state map
            const DeviceState* currentState = _stateMap.at(_currentState);
            const DeviceState* newState = _stateMap.at(_newState);

            // Execute the state exit action on current state before switching to new state
            currentState->InvokeExitAction();

            // Execute the state entry action on the new state
            newState->InvokeEntryAction(_eventData);

            // Ensure exit/entry actions didn't call InternalEvent by accident
            assert(_eventGenerated == false);
        }

        // Switch to the new current state
        SetCurrentState(_newState);

        // Execute the state action passing in event data
        const DeviceState* newCurrentState = _stateMap.at(_currentState);
        assert(newCurrentState != nullptr);

        // Execute the state action passing in event data
        newCurrentState->InvokeEventAction(_eventData);

        // Event data used up, reset it.
        _eventData = {};
    }
}

// Handle external events
void DeviceStateManager::HandleEvent(DeviceEvent eventData)
{
    enum eDSMState currentState = DeviceStateManager::GetCurrentState();
    DeviceStateManager::OnEvent(currentState, eventData);
}

// called once per event.
// Can start the state machine execution.
void DeviceStateManager::OnEvent(eDSMState newState, const DeviceEvent newEvent)
{
    // get state name from map.
    for (StateNameMap::const_iterator it = eDSMState_map.begin(); it != eDSMState_map.end(); ++it) {
        if (it->second == newState) {
            cout << "Received " << newEvent.type << " Event in state " << it->first << endl;
            break;
        }
    }

    // if we are supposed to ignore this state
    if (newState == eDSMState::ST_IGNORED) {
        return;
    }
    else {
        // execute the state engine
        _eventData = newEvent;
        _eventGenerated = true;
        _newState = newState;
        StateEngine();
    }
}

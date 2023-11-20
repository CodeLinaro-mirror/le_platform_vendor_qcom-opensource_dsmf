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

/* Helper function to print event information*/
std::string PrintEvent(const DeviceEvent e)
{
    std:string type, subtype, value;
    for (EventTypeMap::const_iterator it = eDSMEvType_map.begin(); it != eDSMEvType_map.end(); ++it) {
        if (it->second == e.type) {
            type = it->first;
            break;
        }
    }
    if (eDSMEvType::EVENT_TYPE_KEY == e.type) {
        for (KeyEventMap::const_iterator it = eDSMKeyEvent_map.begin(); it != eDSMKeyEvent_map.end(); ++it) {
            if (it->second == e.subtype) {
                subtype = it->first;
                break;
            }
        }
        for (KeyEventValueMap::const_iterator it = eDSMKeyEventValue_map.begin(); it != eDSMKeyEventValue_map.end(); ++it) {
            if (it->second == e.value) {
                value = it->first;
                break;
            }
        }
    }
    else if(eDSMEvType::EVENT_TYPE_CUSTOM == e.type){
        for (CustomEventMap::const_iterator it = eDSMCustomEvent_map.begin(); it != eDSMCustomEvent_map.end(); ++it) {
            if (it->second == e.value) {
                value = it->first;
                break;
            }
        }
    }
    return "(" + type + ", " + subtype + ", " + value + " )";
}

DeviceStateManager::DeviceStateManager() :
    _eventGenerated(false)
{
    SetStateMap();
    SetTransMap();
    if (_currentState >= eDSMState::ST_MAX)
        _currentState = eDSMState::ST_ONBOOT;

    for (StateNameMap::const_iterator it = eDSMState_map.begin(); it != eDSMState_map.end(); ++it) {
        if (it->second == _currentState) {
            cout << "DeviceStateManager started with initial state " << it->first << endl;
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
        // Convert trigger to an event
        DeviceEvent trigger = {};
        std::stringstream triggerName(transitions[i]["trigger"].asString());
        std::string part;
        std::vector<std::string> triggerList;
        while(std::getline(triggerName, part, ':')) { triggerList.push_back(part);}
        if(triggerList.size() >= 1) { // First word is type
            trigger.type = eDSMEvType_map.at(triggerList[0]);
        }
        if(triggerList.size() >= 2) { // last word is value
            if (eDSMEvType::EVENT_TYPE_KEY == trigger.type) {
                trigger.value = eDSMKeyEventValue_map.at(triggerList[triggerList.size()-1]);
            }
            else if(eDSMEvType::EVENT_TYPE_CUSTOM == trigger.type){
                trigger.value = eDSMCustomEvent_map.at(triggerList[triggerList.size()-1]);
            }
        }
        if(triggerList.size() == 3) { // 2nd word is subtype in case of 3 parts.
            if (eDSMEvType::EVENT_TYPE_KEY == trigger.type) {
                trigger.subtype = eDSMKeyEvent_map.at(triggerList[1]);
            }
            else if(eDSMEvType::EVENT_TYPE_CUSTOM == trigger.type){
                trigger.subtype = eDSMCustomEvent_map.at(triggerList[1]);
            }
        }
        cout << "Trigger: " << PrintEvent(trigger) << endl;
        StateTransition* newTransition = new StateTransition(transitionName, from, to, trigger);
        _transitionMap.insert(std::make_pair(transitionName, newTransition));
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
        // Error check that the next state is valid before proceeding
        assert(_nextState < eDSMState::ST_MAX);

        // Event used up, reset the flag
        _eventGenerated = false;

        // Transitioning to a next state?
        if (_nextState != _currentState)
        {
            // Get state objects from the state map
            const DeviceState* currentState = _stateMap.at(_currentState);
            const DeviceState* nextState = _stateMap.at(_nextState);

            // Execute the state exit action on current state before switching to new state
            currentState->InvokeExitAction();

            // Execute the state entry action on the new state
            nextState->InvokeEntryAction(_eventData);

            // Ensure exit/entry actions didn't alter flags by accident
            assert(_eventGenerated == false);
        }

        // Switch to the new current state
        SetCurrentState(_nextState);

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
//Can start the state engine execution if remain in same state.
void DeviceStateManager::HandleEvent(const DeviceEvent eventData)
{
    //Check if the event can trigger a state transition.
    enum eDSMState possibleNextState = _currentState;
    for (TransitionMap::const_iterator it = _transitionMap.begin(); it != _transitionMap.end(); ++it) {
        if (it->second->GetFromState() == _currentState) {
            DeviceEvent tmpEvent = it->second->GetTrigger();
            if( tmpEvent.type == eventData.type &&
                tmpEvent.subtype == eventData.subtype &&
                tmpEvent.value == eventData.value) {
                possibleNextState = it->second->GetToState();
                break;
            }
        }
    }
    // get state name from map.
    for (StateNameMap::const_iterator it = eDSMState_map.begin(); it != eDSMState_map.end(); ++it) {
        if (it->second == possibleNextState) {
            cout << "Received " << PrintEvent(eventData) << " to move to state " << it->first << endl;
            break;
        }
    }
    _eventData = eventData;
    _eventGenerated = true;
    _nextState = possibleNextState;
    // Transitioning to a new state?
    if (_nextState != _currentState) {
        return; //state engine expected to run in ack callback
    }else {
        // execute the state engine
        StateEngine();
    }
}

// called internally
// Can start the state machine execution for state transitions.
void DeviceStateManager::HandleAck()
{
    // execute the state engine
    StateEngine();
}

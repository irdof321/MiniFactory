#include "statemachine.hpp"
#include "event.hpp"
#include "state.hpp"
#include "transition.hpp"
#include <cstddef>
#include <cstdint>
#include <iterator>
#include <map>
#include <optional>
#include <stdexcept>
#include <string>


const SMState* getStateById(std::span<const SMState> states, std::uint16_t id)
{
    for (const auto& state : states) {
        if (state.getId() == id) {
            return &state; 
        }
    }
    return nullptr;
}

StateMachine::StateMachine(
    std::span<const SMState> states,
    std::uint16_t startStateId,
    const TransitionMap& transitions
)
:transitions_(transitions),
    states_(states),
    status_(StateMachineLifecycle::INITIALIZED),
    low_{},
    medium_{},
    high_{},
    currentStateId_(startStateId)
{
    if(states.empty())
    {
        throw std::invalid_argument("State array cannot be null or empty.");
    }
    if (getStateById(states, currentStateId_) == nullptr) {
        throw std::invalid_argument("Start state ID " + std::to_string(currentStateId_) + " was not found in the state list.");
    }
}



void StateMachine::update()
{
    if (status_ != StateMachineLifecycle::RUNNING) {
        return;
    }               
    const SMState* currentState = getStateById(states_, currentStateId_);
    if (currentState == nullptr) {
        throw std::logic_error("Current state ID " + std::to_string(currentStateId_) + " was not found in the state list.");
    }
    std::optional<SMEvent> event_opt;
    // Process the highest-priority queued event first.
    event_opt = high_.popEvent();
    
    if(!event_opt.has_value())
    {
        event_opt = medium_.popEvent();
        
        if(!event_opt.has_value())
        {
            event_opt = low_.popEvent();
            
            if(!event_opt.has_value())
            { 
                currentState->update(*this, nullptr);
                return;
            }
        }
    }
    SMEvent event = event_opt.value();
    auto it_map = transitions_.find({currentStateId_,event.id});
    // If no transition is defined, keep the current state active.
    if (it_map ==  transitions_.end()) {
        currentState->update(*this, nullptr);
        return;
    }

    // Find the destination state before leaving the current state.
    const SMState* state_new = getStateById(states_, it_map->second);
    if (state_new == nullptr) {
        throw std::logic_error("Current state ID " + std::to_string(it_map->second) + " was not found in the state list.");
    }
    currentState->exit(*this, &event);

    currentStateId_ =  it_map->second;
    state_new->enter(*this, &event);
    state_new->update(*this, nullptr);
}

SMStatus StateMachine::pushEvent(const SMEvent& event)
{
    SMStatus queue_status;
    switch (event.priority) {
        
        case EventPriority::HIGH:
            queue_status = high_.pushEvent(event);
            break;
        case EventPriority::MEDIUM:
            queue_status = medium_.pushEvent(event);
            break;
        case EventPriority::LOW:
            queue_status = low_.pushEvent(event);
            break;
        default:
            queue_status = SMStatus::Error;
    }
    return queue_status;
}

void StateMachine::start()
{
    if (status_ != StateMachineLifecycle::INITIALIZED) {
        return;
    }

    const SMState* state = getStateById(states_, currentStateId_);

    if (state == nullptr) {
        throw std::logic_error(
            "Current state ID " +
            std::to_string(currentStateId_) +
            " was not found in the state list."
        );
    }

    status_ = StateMachineLifecycle::RUNNING;
    state->enter(*this, nullptr);
}

void StateMachine::resume()
{
    if (status_ == StateMachineLifecycle::PAUSED) {
        status_ = StateMachineLifecycle::RUNNING;
    }
}

void StateMachine::pause()
{
    if (status_ == StateMachineLifecycle::RUNNING) {
        status_ = StateMachineLifecycle::PAUSED;
    }
}

void StateMachine::stop()
{
    status_ = StateMachineLifecycle::STOPPED;
}

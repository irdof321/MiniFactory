#ifndef MINIFACTORY_CORE_APP_FSM_STATEMACHINE_HPP
#define MINIFACTORY_CORE_APP_FSM_STATEMACHINE_HPP


#include "transition.hpp"
#include "state.hpp"
#include "event.hpp"
#include <cstddef>
#include <cstdint>
#include <span>


enum class StateMachineLifecycle : std::uint8_t {
    INITIALIZED,
    RUNNING,
    PAUSED,
    STOPPED
};

class StateMachine {
    const TransitionMap& transitions_;
    std::span<const SMState> states_;
    StateMachineLifecycle status_;
    SMEventQueue low_;
    SMEventQueue medium_;
    SMEventQueue high_;

    std::uint16_t currentStateId_;

    public:
        StateMachine(
        std::span<const SMState> states,
        std::uint16_t startStateId,
        const TransitionMap& transitions
    );

    void update();
    SMStatus pushEvent(const SMEvent& event);
    void start();
    void resume();
    void pause();
    void stop();

};

#endif // MINIFACTORY_CORE_APP_FSM_STATEMACHINE_HPP

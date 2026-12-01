#ifndef TRANSITION_HPP
#define TRANSITION_HPP

#include <cstdint>

struct StateMachineTransition
{
    std::uint8_t currentStateId;
    std::uint8_t eventId;
    std::uint8_t nextStateId;
};


#endif // TRANSITION_HPP

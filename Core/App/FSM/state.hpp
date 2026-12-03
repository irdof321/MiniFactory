#ifndef STATE_HPP
#define STATE_HPP

#include <cstdint>
#define MAX_NAME_LEN 20

class StateMachine;
struct SMEvent;

using StateCallback = void (*)(
    StateMachine& machine,
    const SMEvent* event
);

class SMState{
    //each time a new state is created it increases. And it will be the id of the new instace
    inline static std::uint16_t count = 0;
private:
    char name_[MAX_NAME_LEN];
    std::uint16_t id_;

    StateCallback onEnter;
    StateCallback onUpdate;
    StateCallback onExit;

    public:
    SMState(const char* name,StateCallback onEnter, StateCallback onUpdate, StateCallback onExit );
    SMState( const SMState& state) = default;

    std::uint16_t getId() const;
    void enter(StateMachine& machine, const SMEvent* event) const;
    void update(StateMachine& machine, const SMEvent* event) const;
    void exit(StateMachine& machine, const SMEvent* event) const;
};

#endif // STATE_HPP

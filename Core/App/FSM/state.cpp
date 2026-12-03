#include "state.hpp"

SMState::SMState(const char* name, StateCallback enterCallback,
				 StateCallback updateCallback, StateCallback exitCallback)
	: name_{}, id_(count++), onEnter(enterCallback),
	  onUpdate(updateCallback), onExit(exitCallback) {
	if (name != nullptr) {
		std::uint8_t i = 0;
		while (i < MAX_NAME_LEN - 1 && name[i] != '\0') {
			name_[i] = name[i];
			++i;
		}
		name_[i] = '\0';
	}
}

std::uint16_t SMState::getId() const {
	return id_;
}

void SMState::enter(StateMachine& machine, const SMEvent* event) const {
    if (onEnter != nullptr) {
        onEnter(machine, event);
    }
}

void SMState::update(StateMachine& machine, const SMEvent* event) const {
    if (onUpdate != nullptr) {
        onUpdate(machine, event);
    }
}

void SMState::exit(StateMachine& machine, const SMEvent* event) const {
    if (onExit != nullptr) {
        onExit(machine, event);
    }
}



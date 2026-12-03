// MiniFactory: host-side unit tests for the actual FSM public API.
// No GoogleTest dependency. Requires C++20 (std::span).
#include "statemachine.hpp"
#include "state.hpp"
#include "event.hpp"
#include "transition.hpp"

#include <array>
#include <cstdint>
#include <exception>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

namespace {

std::vector<std::string> calls;

void record(const char* action, const SMEvent* event) {
    calls.emplace_back(std::string(action) + ":" +
                       (event ? std::to_string(static_cast<unsigned>(event->id)) : "null"));
}

#define EXPECT_TRUE(condition)                                                   \
    do {                                                                         \
        if (!(condition)) {                                                      \
            throw std::runtime_error(std::string(__FILE__) + ":" +               \
                                     std::to_string(__LINE__) +                   \
                                     " expectation failed: " #condition);        \
        }                                                                        \
    } while (false)

void expectCalls(std::initializer_list<const char*> expected) {
    const std::vector<std::string> expectedCalls(expected.begin(), expected.end());
    if (calls != expectedCalls) {
        std::cerr << "Expected calls:\n";
        for (const auto& item : expectedCalls) std::cerr << "  " << item << '\n';
        std::cerr << "Actual calls:\n";
        for (const auto& item : calls) std::cerr << "  " << item << '\n';
        throw std::runtime_error("Unexpected callback sequence");
    }
}

void idleEnter(StateMachine&, const SMEvent* ev)  { record("IDLE.enter", ev); }
void idleUpdate(StateMachine&, const SMEvent* ev) { record("IDLE.update", ev); }
void idleExit(StateMachine&, const SMEvent* ev)   { record("IDLE.exit", ev); }

void activeEnter(StateMachine&, const SMEvent* ev)  { record("ACTIVE.enter", ev); }
void activeUpdate(StateMachine&, const SMEvent* ev) { record("ACTIVE.update", ev); }
void activeExit(StateMachine&, const SMEvent* ev)   { record("ACTIVE.exit", ev); }

void lowEnter(StateMachine&, const SMEvent* ev)    { record("LOW.enter", ev); }
void lowUpdate(StateMachine&, const SMEvent* ev)   { record("LOW.update", ev); }
void lowExit(StateMachine&, const SMEvent* ev)     { record("LOW.exit", ev); }
void medEnter(StateMachine&, const SMEvent* ev)    { record("MED.enter", ev); }
void medUpdate(StateMachine&, const SMEvent* ev)   { record("MED.update", ev); }
void medExit(StateMachine&, const SMEvent* ev)     { record("MED.exit", ev); }
void highEnter(StateMachine&, const SMEvent* ev)   { record("HIGH.enter", ev); }
void highUpdate(StateMachine&, const SMEvent* ev)  { record("HIGH.update", ev); }
void highExit(StateMachine&, const SMEvent* ev)    { record("HIGH.exit", ev); }

void testConstructorValidation() {
    calls.clear();
    TransitionMap transitions;
    bool rejectedEmpty = false;
    try {
        StateMachine machine(std::span<const SMState>{}, 0, transitions);
    } catch (const std::invalid_argument&) {
        rejectedEmpty = true;
    }
    EXPECT_TRUE(rejectedEmpty);

    std::array<SMState, 1> states{
        SMState("IDLE", idleEnter, idleUpdate, idleExit)
    };
    bool rejectedUnknownState = false;
    try {
        StateMachine machine(states, 65535, transitions);
    } catch (const std::invalid_argument&) {
        rejectedUnknownState = true;
    }
    EXPECT_TRUE(rejectedUnknownState);
}

void testStartOnlyOnce() {
    calls.clear();
    std::array<SMState, 1> states{
        SMState("IDLE", idleEnter, idleUpdate, idleExit)
    };
    TransitionMap transitions;
    StateMachine machine(states, states[0].getId(), transitions);
    machine.update();                  // Not running yet.
    expectCalls({});
    machine.start();
    machine.start();                   // Must not invoke enter twice.
    expectCalls({"IDLE.enter:null"});
}

void testIdleTickAndIgnoredEvent() {
    calls.clear();
    std::array<SMState, 1> states{
        SMState("IDLE", idleEnter, idleUpdate, idleExit)
    };
    TransitionMap transitions;         // No transitions defined.
    StateMachine machine(states, states[0].getId(), transitions);
    machine.start();
    calls.clear();
    machine.update();                  // No event: update current state.
    EXPECT_TRUE(machine.pushEvent(SMEvent{42, EventPriority::MEDIUM}) == SMStatus::Ok);
    machine.update();                  // Unhandled event: currently discarded.
    expectCalls({"IDLE.update:null", "IDLE.update:null"});
}

void testTransitionCallbackOrder() {
    calls.clear();
    constexpr std::uint8_t START = 7;
    std::array<SMState, 2> states{
        SMState("IDLE", idleEnter, idleUpdate, idleExit),
        SMState("ACTIVE", activeEnter, activeUpdate, activeExit)
    };
    TransitionMap transitions;
    transitions[{states[0].getId(), START}] = states[1].getId();
    StateMachine machine(states, states[0].getId(), transitions);
    machine.start();
    calls.clear();
    EXPECT_TRUE(machine.pushEvent(SMEvent{START, EventPriority::HIGH}) == SMStatus::Ok);
    machine.update();
    expectCalls({"IDLE.exit:7", "ACTIVE.enter:7", "ACTIVE.update:null"});
    calls.clear();
    machine.update();
    expectCalls({"ACTIVE.update:null"});
}

void testPriorityHighMediumLow() {
    calls.clear();
    std::array<SMState, 4> states{
        SMState("IDLE", idleEnter, idleUpdate, idleExit),
        SMState("LOW", lowEnter, lowUpdate, lowExit),
        SMState("MED", medEnter, medUpdate, medExit),
        SMState("HIGH", highEnter, highUpdate, highExit)
    };
    TransitionMap transitions;
    for (const SMState& state : states) {
        transitions[{state.getId(), 1}] = states[1].getId();
        transitions[{state.getId(), 2}] = states[2].getId();
        transitions[{state.getId(), 3}] = states[3].getId();
    }
    StateMachine machine(states, states[0].getId(), transitions);
    machine.start();
    calls.clear();
    EXPECT_TRUE(machine.pushEvent(SMEvent{1, EventPriority::LOW}) == SMStatus::Ok);
    EXPECT_TRUE(machine.pushEvent(SMEvent{2, EventPriority::MEDIUM}) == SMStatus::Ok);
    EXPECT_TRUE(machine.pushEvent(SMEvent{3, EventPriority::HIGH}) == SMStatus::Ok);
    machine.update();
    machine.update();
    machine.update();
    expectCalls({
        "IDLE.exit:3", "HIGH.enter:3", "HIGH.update:null",
        "HIGH.exit:2", "MED.enter:2", "MED.update:null",
        "MED.exit:1", "LOW.enter:1", "LOW.update:null"
    });
}

void testPauseResumeAndStop() {
    calls.clear();
    std::array<SMState, 1> states{
        SMState("IDLE", idleEnter, idleUpdate, idleExit)
    };
    TransitionMap transitions;
    StateMachine machine(states, states[0].getId(), transitions);
    machine.start();
    calls.clear();
    machine.pause();
    machine.update();                  // Paused: no tick.
    expectCalls({});
    machine.resume();
    machine.update();
    expectCalls({"IDLE.update:null"});
    calls.clear();
    machine.stop();
    machine.update();                  // Stopped: no tick.
    machine.start();                   // Current rule: no restart after stop.
    expectCalls({});
    // Exit/queue cleanup on stop() intentionally NOT tested: TBD by design.
}

void testQueueCapacityAndInvalidPriority() {
    calls.clear();
    std::array<SMState, 1> states{
        SMState("IDLE", idleEnter, idleUpdate, idleExit)
    };
    TransitionMap transitions;
    StateMachine machine(states, states[0].getId(), transitions);
    for (int i = 0; i < MAX_EVENT_QUEUE; ++i) {
        EXPECT_TRUE(machine.pushEvent(SMEvent{9, EventPriority::LOW}) == SMStatus::Ok);
    }
    EXPECT_TRUE(machine.pushEvent(SMEvent{9, EventPriority::LOW}) == SMStatus::QueueFull);
    EXPECT_TRUE(machine.pushEvent(SMEvent{9, static_cast<EventPriority>(255)}) == SMStatus::Error);
    machine.start();
    machine.update();
    EXPECT_TRUE(machine.pushEvent(SMEvent{9, EventPriority::LOW}) == SMStatus::Ok);
}

void testEventQueueFifoAndWraparound() {
    SMEventQueue queue;
    EXPECT_TRUE(!queue.popEvent().has_value());
    for (int i = 0; i < MAX_EVENT_QUEUE; ++i) {
        EXPECT_TRUE(queue.pushEvent(SMEvent{static_cast<std::uint8_t>(i), EventPriority::LOW}) == SMStatus::Ok);
    }
    for (int i = 0; i < 10; ++i) {
        auto ev = queue.popEvent();
        EXPECT_TRUE(ev.has_value());
        EXPECT_TRUE(ev->id == i);
    }
    for (int i = 0; i < 10; ++i) {
        EXPECT_TRUE(queue.pushEvent(SMEvent{static_cast<std::uint8_t>(20 + i), EventPriority::LOW}) == SMStatus::Ok);
    }
    for (int i = 10; i < 30; ++i) {
        auto ev = queue.popEvent();
        EXPECT_TRUE(ev.has_value());
        EXPECT_TRUE(ev->id == i);
    }
    EXPECT_TRUE(!queue.popEvent().has_value());
}

} // namespace

int main() {
    using Test = void (*)();
    const std::array<std::pair<const char*, Test>, 8> tests{{
        {"Constructor rejects invalid states", testConstructorValidation},
        {"Start enters the initial state once", testStartOnlyOnce},
        {"Update and ignored events", testIdleTickAndIgnoredEvent},
        {"Transition callback order", testTransitionCallbackOrder},
        {"HIGH > MEDIUM > LOW priority", testPriorityHighMediumLow},
        {"Pause, resume and stop basics", testPauseResumeAndStop},
        {"Queue capacity and invalid priority", testQueueCapacityAndInvalidPriority},
        {"Queue FIFO and ring-buffer wraparound", testEventQueueFifoAndWraparound},
    }};

    int failures = 0;
    for (const auto& [name, test] : tests) {
        try {
            test();
            std::cout << "[PASS] " << name << '\n';
        } catch (const std::exception& error) {
            ++failures;
            std::cerr << "[FAIL] " << name << ": " << error.what() << '\n';
        } catch (...) {
            ++failures;
            std::cerr << "[FAIL] " << name << ": unknown exception\n";
        }
    }
    std::cout << "\n" << (tests.size() - failures) << "/" << tests.size()
              << " tests passed\n";
    return failures == 0 ? 0 : 1;
}

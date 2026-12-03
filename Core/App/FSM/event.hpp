#ifndef EVENT_HPP
#define EVENT_HPP

#include <optional>
#include <array>

#define MAX_EVENT_QUEUE 20

#include <cstdint>
enum class EventPriority : std::uint8_t {
    LOW,
    MEDIUM,
    HIGH
};

struct SMEvent {
    std::uint8_t id;
    EventPriority priority;
};


enum class SMStatus : std::uint8_t
{
    Ok,
    QueueFull,
    InvalidPriority,
    InvalidLifecycle,
    StateNotFound,
    NoEvent,
    InvalidArgument,
    Error
};


class SMEventQueue {
private:
    std::array<SMEvent, MAX_EVENT_QUEUE> events_{};
    std::uint8_t head_ = 0;
    std::uint8_t tail_ = 0;
    std::uint8_t count_ = 0;

public:
    SMEventQueue() = default;

    SMStatus pushEvent(const SMEvent& event);
    std::optional<SMEvent> popEvent();


};

#endif // EVENT_HPP

#include "event.hpp"


std::optional<SMEvent> SMEventQueue::popEvent()
{
    if (this->count_ == 0) {
        return std::nullopt;
    }
    SMEvent event = this->events_[this->head_];
    this->head_ = (this->head_ + 1U) % MAX_EVENT_QUEUE;
    this->count_--;
    return event;
}

SMStatus SMEventQueue::pushEvent(const SMEvent& event)
{
    if (this->count_ >= MAX_EVENT_QUEUE) {
        return SMStatus::QueueFull;
    }
    this->events_[this->tail_] = event;
    this->count_++;
    this->tail_ = (this->tail_ + 1U) % MAX_EVENT_QUEUE;

    return SMStatus::Ok;
}
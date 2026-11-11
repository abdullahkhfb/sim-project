// src/core/event_queue.cc

#include "core/event_queue.h"

#include <stdexcept>
#include <utility>

namespace core
{

    void EventQueue::Schedule(Event event)
    {
        event.sequence = next_sequence_++;
        queue_.push(std::move(event));
    }

    Event EventQueue::PopNext()
    {
        if (queue_.empty())
        {
            throw std::out_of_range("EventQueue::PopNext called on empty queue");
        }
        Event next = queue_.top();
        queue_.pop();
        return next;
    }

    double EventQueue::PeekNextTime() const
    {
        if (queue_.empty())
        {
            throw std::out_of_range("EventQueue::PeekNextTime called on empty queue");
        }
        return queue_.top().time;
    }

    bool EventQueue::IsEmpty() const
    {
        return queue_.empty();
    }

} // namespace core
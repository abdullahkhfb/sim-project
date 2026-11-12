#include "core/event_queue.h"

#include <utility>

#include "core/check.h"

namespace core {

bool EventQueue::Later::operator()(const Event& lhs, const Event& rhs) const {
  if (lhs.time != rhs.time) {
    return lhs.time > rhs.time;
  }
  if (lhs.priority != rhs.priority) {
    return lhs.priority > rhs.priority;
  }
  return lhs.sequence > rhs.sequence;
}

void EventQueue::Schedule(Event event) {
  event.sequence = next_sequence_++;
  queue_.push(std::move(event));
}

Event EventQueue::PopNext() {
  if (queue_.empty()) {
    Die("EventQueue::PopNext called on an empty queue");
  }
  Event next = queue_.top();
  queue_.pop();
  return next;
}

double EventQueue::PeekNextTime() const {
  if (queue_.empty()) {
    Die("EventQueue::PeekNextTime called on an empty queue");
  }
  return queue_.top().time;
}

bool EventQueue::IsEmpty() const { return queue_.empty(); }

}  // namespace core

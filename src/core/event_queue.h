// Future event list for discrete-event simulations.

#ifndef MODSIM_CORE_EVENT_QUEUE_H_
#define MODSIM_CORE_EVENT_QUEUE_H_

#include <cstdint>
#include <functional>
#include <queue>
#include <vector>

namespace core {

struct Event {
  double time = 0.0;
  int priority = 0;       // Among events at the same time, lower runs first.
  uint64_t sequence = 0;  // Set by EventQueue::Schedule.
  std::function<void()> callback;
};

// Orders events by time, then priority, then insertion order.
class EventQueue {
 public:
  void Schedule(Event event);

  // Removes and returns the earliest event. The queue must not be empty.
  Event PopNext();

  // Returns the time of the earliest event. The queue must not be empty.
  double PeekNextTime() const;

  bool IsEmpty() const;

 private:
  struct Later {
    bool operator()(const Event& lhs, const Event& rhs) const;
  };

  std::priority_queue<Event, std::vector<Event>, Later> queue_;
  uint64_t next_sequence_ = 0;
};

}  // namespace core

#endif  // MODSIM_CORE_EVENT_QUEUE_H_

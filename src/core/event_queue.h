// src/core/event_queue.h
//
// manages feature event list (fel) for discrete-event simulations.
// events are ordered by time, then priority, then insertion order.

#ifndef MODSIM_CORE_EVENT_QUEUE_H_
#define MODSIM_CORE_EVENT_QUEUE_H_

#include <cstdint>
#include <functional>
#include <queue>
#include <vector>

namespace core
{

    /// @brief a single scheduled event.

    struct Event
    {
        double time = 0.0;              ///< absolute simulation time.
        int priority = 0;               ///< lower values execute first.
        std::uint64_t sequence = 0;     ///< tie-breaker for same time/priority.
        std::function<void()> callback; ///< the action to perform.
    };

    /// @brief a priority queue.

    class EventQueue
    {

    public:
        /// @brief adds an event to the queue.
        /// @param event the event to add.

        void Schedule(Event event);

        /// @brief removes and returns event.
        /// @return the next event.
        /// @throws std::out_of_range if the queue is empty.

        Event PopNext();

        /// @brief returns the time of the next event without removing it.
        /// @return the time of the earliest scheduled event.
        /// @throws std::out_of_range if the queue is empty.

        double PeekNextTime() const;

        /// @brief returns true if there are no scheduled events.

        bool IsEmpty() const;

    private:
        struct Compare
        {
            /// @brief orders events by time, then priority, then sequence.
            /// std::priority_queue is a max-heap, so we invert the comparisons
            /// (using > instead of <) to make it a min-heap (earliest first).
            bool operator()(const Event &lhs, const Event &rhs) const
            {
                if (lhs.time != rhs.time)
                    return lhs.time > rhs.time;
                if (lhs.priority != rhs.priority)
                    return lhs.priority > rhs.priority;
                return lhs.sequence > rhs.sequence;
            }
        };

        std::priority_queue<Event, std::vector<Event>, Compare> queue_;
        std::uint64_t next_sequence_ = 0; ///< monotonic counter for tie-breaking.
    };

} // namespace core

#endif // MODSIM_CORE_EVENT_QUEUE_H_
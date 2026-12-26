#pragma once

// The events of a platform, in two lists that never grow after construction: those happening now, and those the user
// reads. Keeping them apart lets things happen (a window closing) while the user goes through the events.

#include <bytee/platform/event.hpp>

#include <cstddef>
#include <cstdint>
#include <span>
#include <vector>

namespace bytee::platform::detail {

class EventQueue {
private:
    std::size_t capacity_;
    std::vector<Event> pending_;   // since the last publish; up to capacity_
    std::vector<Event> published_; // what the user reads; one more, for EventsLost
    std::uint32_t lost_ = 0;       // that did not fit in pending_

public:
    explicit EventQueue(std::size_t capacity)
        : capacity_(capacity) {
        pending_.reserve(capacity + 1); // the lists change places
        published_.reserve(capacity + 1);
    }

    // Once one event is lost, so are the ones after it until the next publish: EventsLost comes last and is true.
    void push(const Event& event) noexcept {
        if (pending_.size() < capacity_) {
            pending_.push_back(event);
        } else {
            ++lost_;
        }
    }
    [[nodiscard]] bool has_pending() const noexcept { return !pending_.empty(); }

    // Hands what happened to the user, in place of what was handed out before.
    void publish() noexcept {
        published_.swap(pending_);
        pending_.clear();
        if (lost_ != 0) {
            published_.push_back(EventsLost{.count = lost_});
            lost_ = 0;
        }
    }
    [[nodiscard]] std::span<const Event> published() const noexcept { return published_; }
};

} // namespace bytee::platform::detail

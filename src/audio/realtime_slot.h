#pragma once

#include <atomic>
#include <memory>
#include <thread>

namespace bridge {

/// Passes a value from the main thread to one audio thread, which never waits, allocates or frees.
template <typename T>
class RealtimeSlot {
public:
    ~RealtimeSlot() { delete current_.load(); }

    /// Main thread: replace the value, then wait until the audio thread has left the old one.
    void publish(std::unique_ptr<const T> next) {
        const T* const old = current_.exchange(next.release());
        while (reading_.load())
            std::this_thread::yield();
        delete old;
    }

    /// Audio thread: use the current value, if there is one.
    template <typename Use>
    void read(Use&& use) noexcept {
        reading_.store(true);
        if (const T* const value = current_.load())
            use(*value);
        reading_.store(false);
    }

private:
    std::atomic<const T*> current_{nullptr};
    std::atomic<bool> reading_{false};
};

} // namespace bridge

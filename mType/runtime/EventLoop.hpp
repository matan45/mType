#pragma once
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <deque>
#include <functional>
#include <map>
#include <memory>
#include <unordered_map>
#include <utility>
#include "LoopBudget.hpp"
#include "LoopInbox.hpp"

namespace value
{
    struct PromiseRejection;
    class RejectionObserver;
}

namespace runtime
{
    /**
     * The event loop of a VM: runs what waits for something once it can go on.
     *
     * - A job runs as soon as the current code is done: what a settled
     *   promise resumes. Jobs run in the order they came, and all of them,
     *   those they add too, before anything else does.
     * - A timer runs when its time has come, the earliest first; of two for
     *   the same time, the one that was added first.
     * - The inbox has what other threads hand over (MYT-640).
     *
     * Everything here belongs to the thread of the VM, except post(), stop()
     * and the signal expectCompletion() gives.
     *
     * The loop has work while there are jobs, timers, items in the inbox,
     * operations expected to complete or references (keepAlive). A call that
     * waits for a promise is no work of its own: one of those has to settle it.
     */
    class EventLoop
    {
    public:
        using Callback = std::function<void()>;
        using RejectionHandler = std::function<void(const value::PromiseRejection&)>;

        EventLoop();
        ~EventLoop();
        EventLoop(const EventLoop&) = delete;
        EventLoop& operator=(const EventLoop&) = delete;

        void enqueueJob(Callback job);
        // A time that has passed counts as now.
        void addTimer(std::chrono::milliseconds delay, Callback callback);

        // Any thread, while the loop is alive: `callback` runs on the thread
        // of the loop, and is destroyed there.
        void post(Callback callback);

        // MYT-640: a background operation is under way. `onComplete` stays
        // here: it runs, and is destroyed, on the thread of the loop, once the
        // returned signal was called. The signal holds neither the loop nor
        // `onComplete`; it may be called from any thread, also when the loop
        // is gone. Call it once, after the data `onComplete` reads is written.
        [[nodiscard]] Callback expectCompletion(Callback onComplete);

        // The loop has work for as long as a copy of this exists: a server
        // that listens. Released on the thread of the loop.
        [[nodiscard]] std::shared_ptr<const void> keepAlive() const { return references; }

        // Runs everything until no work is left; sleeps while it has to wait.
        // What a callback throws ends run(); the rest stays for the next one.
        LoopStatus run(const LoopBudget& budget = {});
        // Runs until `done` holds, from inside a callback too. Drained when it
        // does not and no work is left that could change it. Reports no
        // rejection: the code that waits may still handle it.
        LoopStatus runUntil(const std::function<bool()>& done);
        // Runs what can run now and never sleeps: one step of a host that has
        // a loop of its own. Whether more can run already.
        bool tick();
        // Any thread: run() ends after the callback it is in. A run that has
        // not begun yet ends at once.
        void stop();

        bool hasWork() const;

        // Told about every rejection nobody has handled by the time the jobs
        // are done. Without one it is written to stderr.
        void setRejectionHandler(RejectionHandler handler);
        // What promises tell; it may outlive the loop.
        const std::shared_ptr<value::RejectionObserver>& rejectionObserver() const noexcept;

    private:
        class UnhandledRejections;
        struct Run;
        using Clock = LoopInbox::Clock;
        // The time, then the order in which they were added.
        using TimerKey = std::pair<Clock::time_point, std::uint64_t>;

        LoopStatus runFor(Run& run);
        // One round: every job, then what the inbox has and the timers that are
        // due as it begins, each with the jobs that come of it. False when
        // `run` has to end.
        bool turn(Run& run);
        bool drainInbox(Run& run);
        bool fireTimers(Run& run);
        bool drainJobs(Run& run);
        void deliver(LoopInbox::Item item);
        bool canRunNow() const;
        void waitForWork(const Run& run);
        void reportRejections();

        std::deque<Callback> jobs;
        std::map<TimerKey, Callback> timers;
        std::uint64_t timersAdded = 0;
        std::shared_ptr<LoopInbox> inbox;
        std::unordered_map<LoopInbox::CompletionId, Callback> pendingCompletions;
        LoopInbox::CompletionId nextCompletion = 1;
        std::shared_ptr<const void> references;
        std::shared_ptr<UnhandledRejections> unhandled;
        std::shared_ptr<value::RejectionObserver> observer;  // `unhandled`
        RejectionHandler onRejection;
        std::size_t depth = 0;  // runs inside of each other
    };
}

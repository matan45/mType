#include "EventLoop.hpp"
#include <algorithm>
#include <iostream>
#include <vector>
#include "../value/PromiseReaction.hpp"
#include "RunInterrupt.hpp"

namespace runtime
{
    namespace
    {
        // Further than any program runs; a sum with it does not overflow.
        constexpr std::chrono::milliseconds LONGEST_DELAY = std::chrono::hours(24 * 365 * 100);
        // How often an idle loop looks for a stop request (RunInterrupt).
        constexpr std::chrono::milliseconds INTERRUPT_LOOK{100};
    }

    // The rejections nobody has handled yet. Promises hold it, so it outlives
    // the loop; it takes nothing then.
    class EventLoop::UnhandledRejections final : public value::RejectionObserver
    {
    public:
        void onUnhandled(std::shared_ptr<value::PromiseRejection> rejection) override
        {
            if (!closed) waiting.push_back(std::move(rejection));
        }
        bool empty() const noexcept { return waiting.empty(); }
        std::vector<std::shared_ptr<value::PromiseRejection>> take() { return std::exchange(waiting, {}); }
        void close()
        {
            closed = true;
            take();
        }

    private:
        std::vector<std::shared_ptr<value::PromiseRejection>> waiting;
        bool closed = false;
    };

    // One run of the loop: what ends it, apart from having no work.
    struct EventLoop::Run
    {
        const std::function<bool()>* done = nullptr;
        std::optional<Clock::time_point> deadline;
        std::optional<std::size_t> callbacksLeft;
        LoopStatus status = LoopStatus::Drained;

        // Asked before every callback.
        bool mayGoOn(const LoopInbox& inbox)
        {
            if (RunInterrupt::requested()) throw RunInterrupted();
            if (done && (*done)()) return false;
            if (inbox.stopRequested())
            {
                status = LoopStatus::Stopped;
                return false;
            }
            const bool spent = callbacksLeft && *callbacksLeft == 0;
            if (spent || (deadline && Clock::now() >= *deadline))
            {
                status = LoopStatus::BudgetExceeded;
                return false;
            }
            return true;
        }
        void count()
        {
            if (callbacksLeft) --*callbacksLeft;
        }
    };

    EventLoop::EventLoop()
        : inbox(std::make_shared<LoopInbox>()), references(std::make_shared<char>()),
          unhandled(std::make_shared<UnhandledRejections>()), observer(unhandled)
    {
    }

    EventLoop::~EventLoop()
    {
        // First, so that a background thread that still runs finds it closed.
        // What it handed over is destroyed here, on the thread of the loop.
        const auto undelivered = inbox->close();
        unhandled->close();
        jobs.clear();
        timers.clear();
        pendingCompletions.clear();
    }

    void EventLoop::enqueueJob(Callback job) { jobs.push_back(std::move(job)); }

    void EventLoop::addTimer(std::chrono::milliseconds delay, Callback callback)
    {
        const auto at = Clock::now() + std::clamp(delay, std::chrono::milliseconds(0), LONGEST_DELAY);
        timers.emplace(TimerKey{at, timersAdded++}, std::move(callback));
    }

    void EventLoop::post(Callback callback) { inbox->post(std::move(callback)); }

    EventLoop::Callback EventLoop::expectCompletion(Callback onComplete)
    {
        const auto id = nextCompletion++;
        pendingCompletions.emplace(id, std::move(onComplete));
        return [box = inbox, id] { box->complete(id); };
    }

    void EventLoop::stop() { inbox->requestStop(); }

    void EventLoop::setRejectionHandler(RejectionHandler handler) { onRejection = std::move(handler); }

    const std::shared_ptr<value::RejectionObserver>& EventLoop::rejectionObserver() const noexcept { return observer; }

    bool EventLoop::hasWork() const
    {
        return !jobs.empty() || !timers.empty() || !pendingCompletions.empty() || references.use_count() > 1 ||
               inbox->size() > 0;
    }

    bool EventLoop::canRunNow() const
    {
        return !jobs.empty() || inbox->size() > 0 || (!timers.empty() && timers.begin()->first.first <= Clock::now());
    }

    LoopStatus EventLoop::run(const LoopBudget& budget)
    {
        Run run;
        if (budget.time) run.deadline = Clock::now() + std::min(*budget.time, LONGEST_DELAY);
        run.callbacksLeft = budget.callbacks;
        return runFor(run);
    }

    LoopStatus EventLoop::runUntil(const std::function<bool()>& done)
    {
        Run run;
        run.done = &done;
        return runFor(run);
    }

    LoopStatus EventLoop::runFor(Run& run)
    {
        while (turn(run) && hasWork())
        {
            if (!canRunNow()) waitForWork(run);
        }
        // Only the outermost run ends with it: those inside of it end too.
        if (run.status == LoopStatus::Stopped && depth == 0) inbox->clearStop();
        return run.status;
    }

    bool EventLoop::tick()
    {
        Run run;
        const bool goesOn = turn(run);
        if (!goesOn && depth == 0) inbox->clearStop();
        return goesOn && canRunNow();
    }

    bool EventLoop::turn(Run& run)
    {
        struct Inside
        {
            std::size_t& depth;
            explicit Inside(std::size_t& runs) : depth(runs) { ++depth; }
            ~Inside() { --depth; }
        } inside(depth);
        return drainJobs(run) && drainInbox(run) && fireTimers(run);
    }

    bool EventLoop::drainJobs(Run& run)
    {
        while (run.mayGoOn(*inbox))
        {
            if (jobs.empty())
            {
                if (!run.done) reportRejections();
                if (jobs.empty()) return run.mayGoOn(*inbox);
                continue;
            }
            const auto job = std::move(jobs.front());
            jobs.pop_front();
            run.count();
            job();
        }
        return false;
    }

    bool EventLoop::drainInbox(Run& run)
    {
        // Those there are now: what they add waits for the next turn.
        for (auto left = inbox->size(); left > 0; --left)
        {
            auto item = inbox->take();
            if (!item) break;  // a callback ran the loop itself
            run.count();
            deliver(std::move(*item));
            if (!drainJobs(run)) return false;
        }
        return true;
    }

    void EventLoop::deliver(LoopInbox::Item item)
    {
        if (const auto* callback = std::get_if<Callback>(&item))
        {
            (*callback)();
            return;
        }
        auto expected = pendingCompletions.extract(std::get<LoopInbox::CompletionId>(item));
        if (!expected.empty()) expected.mapped()();  // empty: signalled twice
    }

    bool EventLoop::fireTimers(Run& run)
    {
        const TimerKey end{Clock::now(), timersAdded};
        while (!timers.empty() && timers.begin()->first < end)
        {
            const auto due = timers.extract(timers.begin());
            run.count();
            due.mapped()();
            if (!drainJobs(run)) return false;
        }
        return true;
    }

    void EventLoop::waitForWork(const Run& run)
    {
        auto until = run.deadline;
        if (!timers.empty())
        {
            const auto next = timers.begin()->first.first;
            until = until ? std::min(*until, next) : next;
        }
        if (RunInterrupt::expected())
        {
            const auto look = Clock::now() + INTERRUPT_LOOK;
            until = until ? std::min(*until, look) : look;
        }
        inbox->wait(until);
    }

    void EventLoop::reportRejections()
    {
        // In a run inside another one, the code that waits may still handle one.
        if (depth != 1 || unhandled->empty()) return;
        for (const auto& rejection : unhandled->take())
        {
            if (rejection->handled) continue;
            if (onRejection) onRejection(*rejection);
            else std::cerr << "Unhandled rejection: " << rejection->message << std::endl;
            if (inbox->stopRequested()) return;
        }
    }
}

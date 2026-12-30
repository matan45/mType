#pragma once

#include "../value/ValueType.hpp"
#include <cstddef>
#include <cstdint>
#include <exception>
#include <memory>
#include <deque>
#include <mutex>
#include <unordered_map>
#include <functional>
#include <chrono>
#include <vector>

namespace vm::runtime {
    // Forward declarations
    class VirtualMachine;
    class ExecutionContext;
}

namespace value {
    class PromiseValue;
}

namespace runtime {

    /**
     * @brief State of an asynchronous task
     */
    enum class TaskState {
        PENDING,    // Not yet started
        RUNNING,    // Currently executing
        SUSPENDED,  // Waiting on promise or I/O
        COMPLETED,  // Finished successfully
        FAILED      // Encountered error
    };

    /**
     * @brief Saved execution state for task suspension/resumption
     */
    struct ExecutionSnapshot {
        size_t instructionPointer;
        std::vector<value::Value> stack;
        std::unordered_map<std::string, value::Value> locals;

        // For nested function calls
        std::vector<size_t> callStack;
    };

    /**
     * @brief Represents an asynchronous task in the event loop
     */
    struct Task {
        size_t taskId;
        TaskState state;

        // Execution state
        std::shared_ptr<ExecutionSnapshot> snapshot;

        // The function to execute (for initial scheduling)
        std::function<value::Value()> function;

        // Promise this task will fulfill
        std::shared_ptr<value::PromiseValue> resultPromise;

        // Promise this task is waiting on (if suspended)
        std::shared_ptr<value::PromiseValue> waitingOn;

        // Callback to resume execution
        std::function<void(value::Value)> resumeCallback;

        // VM reference (optional, for setting task ID before execution)
        // Uses weak_ptr to prevent dangling pointer crashes if VM is destroyed
        std::weak_ptr<vm::runtime::VirtualMachine> vm;

        // Priority for scheduling (higher = more urgent)
        int priority;

        // When this task was scheduled
        std::chrono::steady_clock::time_point scheduledAt;

        // Error information if failed
        std::string errorMessage;
        // What the function threw, with its type, place and stack trace.
        std::exception_ptr failure;

        Task(size_t id)
            : taskId(id)
            , state(TaskState::PENDING)
            , vm()  // Default-constructed weak_ptr (empty)
            , priority(0)
            , scheduledAt(std::chrono::steady_clock::now())
        {}
    };

    /**
     * @brief Delayed task (for setTimeout, etc.)
     */
    struct DelayedTask {
        std::shared_ptr<Task> task;
        std::chrono::steady_clock::time_point executeAt;

        bool isReady() const {
            return std::chrono::steady_clock::now() >= executeAt;
        }
    };

    /**
     * @brief Event Loop for cooperative multitasking
     *
     * Implements a single-threaded event loop that schedules and executes
     * async tasks cooperatively. Tasks can suspend themselves when waiting
     * for promises and resume when promises are fulfilled.
     *
     * Design:
     * - Single-threaded: tasks, promises and every script value belong to
     *   the loop's thread (the VM thread). Nothing here is locked except
     *   the inbox below.
     * - Cooperative (tasks must explicitly yield)
     * - Priority-based scheduling
     * - Supports delayed execution (setTimeout)
     * - Background threads (network workers, a server's accept thread) reach
     *   the loop through post() and the signal of expectCompletion() only
     *   (MYT-640); both go through the mutex-guarded inbox, drained by tick().
     *
     * Usage:
     * @code
     * EventLoop loop;
     * loop.scheduleTask([]() { return asyncFunction(); });
     * loop.run();  // Run until all tasks complete
     * @endcode
     */
    class EventLoop {
    private:
        // Task queues
        std::deque<std::shared_ptr<Task>> readyQueue;           // Tasks ready to run
        std::unordered_map<size_t, std::shared_ptr<Task>> suspendedTasks;  // Waiting tasks
        std::unordered_map<size_t, std::shared_ptr<Task>> allTasks;        // All tasks
        std::deque<DelayedTask> delayedTasks;                   // Scheduled for future

        // State
        size_t nextTaskId;
        std::shared_ptr<Task> currentTask;
        bool running;
        bool shouldStop;

        // Priority aging configuration
        // Age bonus = (wait_time_ms / agingInterval)
        // Default: 1 priority point per 100ms of waiting
        int agingInterval;

    public:
        EventLoop();
        ~EventLoop();

        /**
         * @brief Schedule a new async task for execution
         * @param asyncFunction The async function to execute
         * @return Task ID for tracking
         */
        size_t scheduleTask(
            std::function<value::Value()> asyncFunction
        );

        /**
         * @brief Schedule a delayed task (setTimeout)
         * @param asyncFunction The function to execute
         * @param delayMs Delay in milliseconds
         * @return Task ID
         */
        size_t scheduleDelayedTask(
            std::function<value::Value()> asyncFunction,
            int delayMs,
            int priority = 0
        );

        /**
         * @brief Suspend current task and wait for promise
         * @param promise The promise to wait for
         */
        void suspendCurrentTask(std::shared_ptr<value::PromiseValue> promise);

        /**
         * @brief Resume a suspended task when promise resolves
         * @param taskId ID of task to resume
         * @param resolvedValue Value the promise resolved to
         */
        void resumeTask(size_t taskId, value::Value resolvedValue);

        /**
         * @brief Cancel a task
         * @param taskId ID of task to cancel
         */
        void cancelTask(size_t taskId);

        /**
         * @brief Set VM reference for a task (for automatic task ID setting)
         * @param taskId ID of the task
         * @param vmPtr Shared pointer to the VirtualMachine
         */
        void setTaskVM(size_t taskId, std::shared_ptr<vm::runtime::VirtualMachine> vmPtr);

        /**
         * @brief Run the event loop until all tasks complete
         */
        void run();

        /**
         * @brief Execute one iteration of the event loop
         * @return true if there are more tasks to process
         */
        bool tick();

        /**
         * @brief Run the loop until `done` holds, from inside a running task
         *
         * For a wait that cannot suspend its task, because native frames
         * (compiled code, a native that called back into the script) stand
         * between the task and the wait. The calling task goes on afterwards
         * as the current one; other tasks and timers run meanwhile.
         *
         * @return false when `done` does not hold and nothing is left to run
         *         that could change it
         */
        bool runUntil(const std::function<bool()>& done);

        /**
         * @brief Whether `taskId` is the task being executed, so that
         *        suspendCurrentTask() suspends that one
         */
        bool isRunning(size_t taskId) const;

        /**
         * @brief Stop the event loop gracefully
         */
        void stop();

        /**
         * @brief Post a callback to run on the loop's thread at the next tick
         *
         * Thread-safe: may be called from a background thread while the
         * loop is alive (the caller keeps it alive). The callback is
         * destroyed on the loop's thread, after it ran or with the loop.
         */
        void post(std::function<void()> callback);

        /**
         * @brief Expect a background operation to complete (MYT-640)
         *
         * Call on the loop's thread. `onComplete` stays with the loop: it
         * runs on the loop's thread at the first tick after the returned
         * signal was called, and is destroyed there (after it ran, or with
         * the loop). So it may own script values and promises. Until then
         * the loop has work: tick() returns true and run() keeps going.
         *
         * The returned signal is all the background thread needs. It holds
         * neither the loop nor `onComplete`, may be called from any thread,
         * and does nothing once the loop is gone: a worker that outlives its
         * interpreter touches no VM state. Call it once, after the plain
         * data `onComplete` reads has been written.
         */
        std::function<void()> expectCompletion(std::function<void()> onComplete);

        /**
         * @brief Get a task by ID
         * @param taskId The ID of the task to retrieve
         * @return Shared pointer to the task, or nullptr if not found
         */
        std::shared_ptr<Task> getTask(size_t taskId) const;

    private:
        void executeTask(std::shared_ptr<Task> task);
        void checkCompletedPromises();
        void moveReadyDelayedTasks();
        std::shared_ptr<Task> selectNextTask();
        void cleanupCompletedTasks();
        // Something is ready, due later, or expected from a background
        // thread. Suspended tasks alone are not: they wait for one of these.
        bool canProgress() const;

        // What background threads hand to the loop: the only state of the
        // loop another thread touches, always under `mutex`. Shared with the
        // completion signals so one called after the loop is gone finds the
        // inbox closed instead of a dangling loop.
        struct Inbox
        {
            std::mutex mutex;
            std::deque<std::function<void()>> callbacks;  // post()
            std::deque<std::uint64_t> completed;          // signalled completions
            bool closed = false;                          // the loop is gone
        };
        std::shared_ptr<Inbox> inbox;

        // expectCompletion's callbacks, by id. Loop thread only.
        std::unordered_map<std::uint64_t, std::function<void()>> pendingCompletions;
        std::uint64_t nextCompletionId = 1;

        // Runs what background threads handed over since the last tick.
        void drainInbox();
    };

} // namespace runtime

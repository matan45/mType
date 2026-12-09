#pragma once

#include "NetErrors.hpp"
#include "../value/AsyncPromiseValue.hpp"
#include "../runtime/EventLoop.hpp"

#include <functional>
#include <iostream>
#include <memory>
#include <optional>
#include <string>
#include <thread>
#include <exception>
#include <utility>

namespace net
{
    namespace detail
    {
        inline void settleResolve(const std::shared_ptr<value::AsyncPromiseValue>& promise,
                                  const value::Value& v)
        {
            try { promise->resolve(v); }
            catch (const std::exception& e) {
                std::cerr << "[net] promise resolve failed: " << e.what() << std::endl;
            }
            catch (...) {
                std::cerr << "[net] promise resolve failed: unknown error" << std::endl;
            }
        }

        // MYT-644: with an environment the promise is rejected with a
        // Network*Exception instance (NetErrors.hpp), which a script can
        // catch; getError() keeps the raw text either way.
        inline void settleReject(const std::shared_ptr<value::AsyncPromiseValue>& promise,
                                 const std::shared_ptr<environment::Environment>& env,
                                 const std::string& msg)
        {
            rejectWithNetError(*promise, env, msg);
        }

        // What a worker thread leaves for the VM thread: plain data only.
        template<typename T>
        struct WorkOutcome
        {
            std::optional<T> result;  // empty when work() threw
            std::string error;        // what it threw
        };

        // Runs `work` (on the worker thread) and records what it returned or
        // threw.
        template<typename T>
        void recordOutcome(WorkOutcome<T>& outcome, const std::function<T()>& work) noexcept
        {
            try
            {
                outcome.result.emplace(work());
            }
            catch (const std::exception& e)
            {
                outcome.error = e.what();
            }
            catch (...)
            {
                outcome.error = "unknown error";
            }
        }
    }

    // Runs `work()` on a worker thread and settles the returned promise on
    // the VM thread, through `eventLoop`.
    //
    // Only the VM thread touches VM state (MYT-640). The worker runs `work`
    // and nothing else: it must return plain data (no value::Value, no
    // object, no class lookup). `convert` turns that data into a
    // value::Value on the VM thread, when the loop picks the completion up,
    // and the promise is resolved there. `convert` used to run on the
    // worker, where it used the instance pool and the class registry at the
    // same time as the VM thread, with no lock.
    //
    // The worker holds neither the promise nor `convert`: they stay with the
    // loop (EventLoop::expectCompletion), so a worker that outlives its
    // interpreter releases no script value and reaches no freed loop.
    //
    // If `work()` throws, the exception's what() is used as the rejection
    // reason. Callers should prefix the message with "dns:", "timeout:", or
    // "connection:" so NetErrors can map it to the right mType exception
    // class. A `convert` that throws rejects the promise the same way.
    //
    // MYT-644: pass the script's environment (`ctx.env`) so the rejection
    // carries a Network*Exception instance a script can catch. Without one
    // the promise is rejected with the text only, which `catch` cannot match.
    template<typename T>
    std::shared_ptr<value::AsyncPromiseValue> runAsync(
        ::runtime::EventLoop& eventLoop,
        std::function<T()> work,
        std::function<value::Value(T)> convert,
        std::shared_ptr<environment::Environment> env = nullptr)
    {
        auto promise = std::make_shared<value::AsyncPromiseValue>();
        auto outcome = std::make_shared<detail::WorkOutcome<T>>();

        auto signalDone = eventLoop.expectCompletion(
            [promise, outcome, convert = std::move(convert), env = std::move(env)]() {
                if (!outcome->result.has_value())
                {
                    detail::settleReject(promise, env, outcome->error);
                    return;
                }
                try
                {
                    detail::settleResolve(promise, convert(std::move(*outcome->result)));
                }
                catch (const std::exception& e)
                {
                    detail::settleReject(promise, env, e.what());
                }
            });

        try
        {
            std::thread([outcome, signalDone, work = std::move(work)]() {
                detail::recordOutcome(*outcome, work);
                signalDone();
            }).detach();
        }
        catch (const std::exception& e)
        {
            // No worker (the system is out of threads): the loop rejects the
            // promise, so the completion does not wait for a signal forever.
            outcome->error = std::string("connection:could not start a worker thread: ") + e.what();
            signalDone();
        }

        return promise;
    }

    // Variant for void-returning work: the promise resolves with null.
    inline std::shared_ptr<value::AsyncPromiseValue> runAsyncVoid(
        ::runtime::EventLoop& eventLoop,
        std::function<void()> work,
        std::shared_ptr<environment::Environment> env = nullptr)
    {
        return runAsync<bool>(
            eventLoop,
            [work = std::move(work)]() { work(); return true; },
            [](bool) -> value::Value { return nullptr; },
            std::move(env));
    }
}

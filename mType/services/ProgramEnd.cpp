#include "ProgramEnd.hpp"
#include <memory>
#include "../runtime/EventLoop.hpp"
#include "../value/PromiseReaction.hpp"
#include "../vm/runtime/VirtualMachine.hpp"

namespace services
{
    void runToEnd(vm::runtime::VirtualMachine& vm)
    {
        auto* loop = vm.getEventLoop();
        if (!loop) return;

        std::shared_ptr<const value::PromiseRejection> unhandled;
        const auto& host = vm.getRejectionHandler();
        loop->setRejectionHandler(host ? host : [&](const value::PromiseRejection& rejection)
        {
            unhandled = std::make_shared<value::PromiseRejection>(rejection);
            loop->stop();
        });
        struct Restore
        {
            ::runtime::EventLoop& loop;
            const ::runtime::EventLoop::RejectionHandler& handler;
            ~Restore() { loop.setRejectionHandler(handler); }
        } restore{*loop, host};

        const auto status = loop->run(vm.getProgramBudget());
        if (unhandled) vm.throwUnhandled(*unhandled);
        vm.finishScript(status);
    }
}

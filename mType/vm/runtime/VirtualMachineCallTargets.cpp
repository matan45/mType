#include "VirtualMachine.hpp"
#include <atomic>
#include <cstddef>
#include <cstdint>
#include <span>
#include <string>
#include "utils/CallTargetResolver.hpp"
#include "utils/NativeObjectMethods.hpp"
#include "../../environment/registry/CallTargetCache.hpp"
#include "../../environment/registry/ClassDefinition.hpp"
#include "../../environment/registry/ConstructorDefinition.hpp"
#include "../../environment/registry/MethodDefinition.hpp"
#include "../../errors/MethodNotFoundException.hpp"
#include "../../errors/RuntimeException.hpp"

// MYT-549: resolving a method or constructor to the program and compiled
// body an interop call runs (see utils/ResolvedCallTarget.hpp).
namespace vm::runtime
{
    namespace
    {
        // The name the interop entries always looked up: "Class::m[/sig]",
        // "$static" appended for a static method. Tried first, so the frame
        // name (and every stack trace) stays what it was.
        std::string legacyName(const std::string& className, const std::string& member,
                               const std::string& signature, bool isStatic)
        {
            std::string name = className + "::" + member;
            if (!signature.empty())
            {
                name += "/" + signature;
            }
            if (isStatic)
            {
                name += "$static";
            }
            return name;
        }

        bool takeCached(const runtimeTypes::klass::CallTargetCache& cache, utils::ResolvedCallTarget& target)
        {
            if (cache.tag != target.programTag || cache.function == nullptr)
            {
                return false;
            }
            target.program = static_cast<const bytecode::BytecodeProgram*>(cache.program);
            target.function = static_cast<const bytecode::BytecodeProgram::FunctionMetadata*>(cache.function);
            target.programIndex = cache.programIndex;
            target.frameName = bytecode::FunctionNameHandle{cache.frameName};
            return true;
        }

        // Fills program, index, body and frame name of `target` from the
        // programs; false when none has any of `names`.
        bool search(const VirtualMachine& vm, runtimeTypes::klass::CallTargetCache& cache,
                    std::span<const std::string> names, const std::string& staticPrefix,
                    utils::ResolvedCallTarget& target)
        {
            auto match = utils::CallTargetResolver::find(vm.getProgram(), vm.getLoadedPrograms(), names, staticPrefix);
            if (!match)
            {
                return false;
            }
            target.program = match->program;
            target.programIndex = match->programIndex;
            target.function = match->function;
            target.frameName = match->program->internFrameName(match->name);
            if (match->cacheable)
            {
                cache = runtimeTypes::klass::CallTargetCache{target.programTag, target.program, target.function,
                                                             target.programIndex, target.frameName.id};
            }
            return true;
        }

        [[noreturn]] void throwNoBytecode(const char* what, const std::string& name)
        {
            throw errors::RuntimeException(std::string(what) + " '" + name +
                "' has no bytecode. Bytecode compilation is required for VM execution.");
        }
    }

    uint64_t VirtualMachine::nextProgramTag() noexcept
    {
        static std::atomic<uint64_t> counter{0};
        return counter.fetch_add(1, std::memory_order_relaxed) + 1;
    }

    utils::ResolvedCallTarget VirtualMachine::resolveInstanceTarget(
        const runtimeTypes::klass::ClassDefinition& receiverClass, const std::string& methodName, size_t argCount)
    {
        // One walk gives the dispatched method (an override wins) and the
        // class declaring it; the cache sits on that method. The cached
        // lookup is read in place (no shared_ptr or string copies per call).
        const auto& lookup = receiverClass.findInstanceMethodCachedEntry(methodName, argCount);
        if (!lookup.method)
        {
            // MYT-46: typed, so the converter reports MT-E1007.
            throw errors::MethodNotFoundException(methodName, receiverClass.getName());
        }
        const auto& method = *lookup.method;
        utils::ResolvedCallTarget target;
        target.programTag = programTag;
        target.definingClassName = lookup.definingClassName;
        target.methodName = methodName;
        target.isAsync = method.getIsAsync();
        if (takeCached(method.getCallTargetCache(), target))
        {
            return target;
        }
        const std::string legacy = legacyName(lookup.definingClassName, methodName, method.getTypeSignature(), false);
        const std::string names[] = {legacy, method.getLinkName(), lookup.qualifiedName};
        if (search(*this, method.getCallTargetCache(), names, std::string(), target))
        {
            return target;
        }
        // Object's own toString / equals / hashCode / getClass have no body:
        // answered natively, as the interpreter and the JIT do.
        if (utils::NativeObjectMethods::isObjectMethodName(methodName))
        {
            target.kind = utils::ResolvedCallTarget::Kind::NativeObjectMethod;
            return target;
        }
        throwNoBytecode("Method", legacy);
    }

    utils::ResolvedCallTarget VirtualMachine::resolveStaticTarget(
        const runtimeTypes::klass::ClassDefinition& classDef, const std::string& methodName, size_t argCount)
    {
        auto method = classDef.findStaticMethod(methodName, argCount);
        if (!method)
        {
            throw errors::MethodNotFoundException(methodName, classDef.getName());  // MYT-46
        }
        utils::ResolvedCallTarget target;
        target.programTag = programTag;
        target.definingClassName = classDef.getName();
        target.methodName = methodName;
        target.isStatic = true;
        target.isAsync = method->getIsAsync();
        if (takeCached(method->getCallTargetCache(), target))
        {
            return target;
        }
        const std::string legacy = legacyName(classDef.getName(), methodName, method->getTypeSignature(),
                                              method->isStatic());
        const std::string names[] = {legacy, method->getLinkName()};
        const std::string prefix = method->isStatic() ? classDef.getName() + "::" + methodName : std::string();
        if (search(*this, method->getCallTargetCache(), names, prefix, target))
        {
            return target;
        }
        throwNoBytecode("Static method", legacy);
    }

    utils::ResolvedCallTarget VirtualMachine::resolveConstructorTarget(
        const runtimeTypes::klass::ConstructorDefinition& ctor, const std::string& className)
    {
        utils::ResolvedCallTarget target;
        target.programTag = programTag;
        target.definingClassName = className;
        // The hot path (jit_new_object -> createObject): no string is built
        // when the cache holds the body for this program set.
        if (takeCached(ctor.getCallTargetCache(), target))
        {
            return target;
        }
        const std::string signature = ctor.getTypeSignature();
        const std::string legacy = signature.empty() ? className + "::<init>" : className + "::<init>/" + signature;
        const std::string names[] = {legacy, ctor.getLinkName()};
        if (search(*this, ctor.getCallTargetCache(), names, std::string(), target))
        {
            return target;
        }
        throwNoBytecode("Constructor", legacy);
    }
}

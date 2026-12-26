#include "VirtualMachine.hpp"
#include <atomic>
#include <cstddef>
#include <cstdint>
#include <span>
#include <string>
#include "utils/CallTargetResolver.hpp"
#include "utils/EqualsOverload.hpp"
#include "utils/NativeObjectMethods.hpp"
#include "utils/UnloadedClass.hpp"
#include "../MethodSignature.hpp"
#include "../../environment/Environment.hpp"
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
        using runtimeTypes::klass::MethodDefinition;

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
                    std::span<const std::string> names, utils::ResolvedCallTarget& target)
        {
            auto match = utils::CallTargetResolver::find(vm.getProgram(), vm.getLoadedPrograms(), names);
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

        /// What a body search needs besides the method: the class that
        /// defines it, its mangled name and whether the call has no receiver.
        struct BodyQuery
        {
            const std::string& definingClassName;
            const std::string& qualifiedName;
            bool isStatic;
        };

        // The compiled body of exactly `method` (no dispatch), cached on the
        // method for the VM's program tag. Object's own toString / equals /
        // hashCode / getClass have no body: answered natively, as the
        // interpreter and the JIT do.
        utils::ResolvedCallTarget bodyOf(const VirtualMachine& vm, const MethodDefinition& method,
                                         const BodyQuery& query)
        {
            utils::ResolvedCallTarget target;
            target.programTag = vm.getProgramTag();
            target.definingClassName = query.definingClassName;
            target.methodName = method.getName();
            target.isStatic = query.isStatic;
            target.isAsync = method.getIsAsync();
            if (takeCached(method.getCallTargetCache(), target))
            {
                return target;
            }
            const std::string legacy = legacyName(query.definingClassName, target.methodName,
                                                  method.getTypeSignature(), method.isStatic());
            const std::string names[] = {legacy, method.getLinkName(), query.qualifiedName};
            if (search(vm, method.getCallTargetCache(), names, target))
            {
                return target;
            }
            if (!query.isStatic && utils::NativeObjectMethods::isObjectMethodName(target.methodName))
            {
                target.kind = utils::ResolvedCallTarget::Kind::NativeObjectMethod;
                return target;
            }
            throwNoBytecode(query.isStatic ? "Static method" : "Method", legacy);
        }

        // The body of the method that `receiverClass` runs for `callName`.
        utils::ResolvedCallTarget dispatchedTarget(const VirtualMachine& vm,
                                                   const runtimeTypes::klass::ClassDefinition& receiverClass,
                                                   const runtimeTypes::klass::ClassDefinition::MethodLookupResult& found,
                                                   const std::string& callName)
        {
            utils::UnloadedClass::requireCallable(receiverClass, found, vm.getEnvironment());
            auto target = bodyOf(vm, *found.method, BodyQuery{found.definingClassName, found.qualifiedName, false});
            if (utils::EqualsOverload::needsArgumentCheck(callName, *found.method))
            {
                target.equalsOverload = found.method;
            }
            return target;
        }

        size_t userArity(const MethodDefinition& method)
        {
            const size_t count = method.getParameters().size();
            return (!method.isStatic() && count > 0) ? count - 1 : count;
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
        const auto& lookup = receiverClass.findInstanceMethodForCallNameCached(methodName, argCount, *environment);
        if (!lookup.method || userArity(*lookup.method) != argCount)
        {
            // MYT-46: typed, so the converter reports MT-E1007.
            throw errors::MethodNotFoundException(methodName, receiverClass.getName());
        }
        return dispatchedTarget(*this, receiverClass, lookup, methodName);
    }

    utils::ResolvedCallTarget VirtualMachine::resolveStaticTarget(
        const runtimeTypes::klass::ClassDefinition& classDef, const std::string& methodName, size_t argCount)
    {
        const auto method = classDef.findStaticMethodNamed(methodName, argCount);
        if (!method)
        {
            throw errors::MethodNotFoundException(methodName, classDef.getName());  // MYT-46
        }
        return resolveDeclaredTarget(*method, classDef.getName());
    }

    utils::ResolvedCallTarget VirtualMachine::resolveDeclaredTarget(const runtimeTypes::klass::MethodDefinition& method,
                                                                    const std::string& definingClassName)
    {
        const std::string qualifiedName =
            MethodSignature::fromMethodDefinition(&method).toMangledName(definingClassName, method.isStatic());
        return bodyOf(*this, method, BodyQuery{definingClassName, qualifiedName, method.isStatic()});
    }

    utils::ResolvedCallTarget VirtualMachine::resolveOverrideTarget(
        const runtimeTypes::klass::ClassDefinition& receiverClass, const runtimeTypes::klass::MethodDefinition& declared,
        const std::string& declaringClassName)
    {
        if (declared.isStatic())
        {
            return resolveDeclaredTarget(declared, declaringClassName);
        }
        const auto lookup = receiverClass.findOverrideOf(declared, declaringClassName, *environment);
        if (lookup.method)
        {
            return dispatchedTarget(*this, receiverClass, lookup, declared.getName() + "/" + declared.getTypeSignature());
        }
        if (!declared.isAbstract())
        {
            return resolveDeclaredTarget(declared, declaringClassName);
        }
        throw errors::MethodNotFoundException(declared.getName(), receiverClass.getName());
    }

    utils::ResolvedCallTarget VirtualMachine::resolveConstructorTarget(
        const runtimeTypes::klass::ConstructorDefinition& ctor, const std::string& className)
    {
        utils::ResolvedCallTarget target;
        target.programTag = programTag;
        target.definingClassName = className;
        // The hot path (jit_new_object -> createObjectFromJit): no string is built
        // when the cache holds the body for this program set.
        if (takeCached(ctor.getCallTargetCache(), target))
        {
            return target;
        }
        const std::string signature = ctor.getTypeSignature();
        const std::string legacy = signature.empty() ? className + "::<init>" : className + "::<init>/" + signature;
        const std::string names[] = {legacy, ctor.getLinkName()};
        if (search(*this, ctor.getCallTargetCache(), names, target))
        {
            return target;
        }
        throwNoBytecode("Constructor", legacy);
    }
}

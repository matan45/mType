#pragma once
// MYT-228: shared runtime helper for resolving a type-parameter name
// against a single CallFrame. Used by:
//   - TypeExecutor::boundTypeName — the type a cast or `isClassOf` in the
//     running frame names, for the interpreter and the JIT's helpers.
//   - TypeExecutor::handleBindTypeArgs — forward-from-caller resolution
//     for valueKind=ForwardFromCaller; consults the caller frame only
//     (callStack.back() before pushCallFrame).
//   - jit_bind_type_args in vm/jit/ — same logic, called from the
//     JIT-emitted helper site.
//
// The previous implementation duplicated this two-source walk in five
// places. Centralising it here keeps the precedence rule consistent
// (per-frame typeArgBindings beats receiver class-level bindings).

#include <algorithm>
#include <cctype>
#include <optional>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>
#include "InheritedTypeBindings.hpp"
#include "UnknownTypeArgument.hpp"
#include "../../bytecode/TypeParameterMark.hpp"
#include "../context/ExecutionContext.hpp"
#include "../../../environment/registry/ClassDefinition.hpp"
#include "../../../types/TypeConversionUtils.hpp"
#include "../../../value/ObjectInstance.hpp"

namespace vm::runtime::utils
{
    // Whether code of the class `codeOwner` runs for a receiver whose class
    // inherits it: it names the type parameters of the class that declares it.
    inline bool isInheritedCode(const runtimeTypes::klass::ObjectInstance* receiver, const std::string& codeOwner)
    {
        const auto* receiverClass = receiver ? receiver->getClassDefinitionRaw() : nullptr;
        return receiverClass && receiverClass->hasParentClass() && !codeOwner.empty() &&
               receiverClass->getName() != codeOwner;
    }

    // Null also for an argument that is recorded as unknown.
    inline const std::string* findTypeArg(const TypeArgMap& bindings, const std::string& paramName)
    {
        const auto it = bindings.find(paramName);
        return it == bindings.end() || it->second.empty() || it->second == UNKNOWN_TYPE_ARGUMENT ? nullptr : &it->second;
    }

    // The type argument `receiver` has for `paramName`, as code of the class
    // `codeOwner` names it. See resolveTypeParamInFrame.
    inline const std::string* resolveTypeParamOfReceiver(
        const runtimeTypes::klass::ObjectInstance& receiver,
        const std::string& codeOwner,
        const std::string& paramName,
        std::string& storage)
    {
        if (!isInheritedCode(&receiver, codeOwner))
        {
            return findTypeArg(receiver.getGenericTypeBindings(), paramName);
        }
        auto inherited = inheritedTypeArgument(receiver, codeOwner, paramName);
        if (!inherited)
        {
            return nullptr;
        }
        storage = std::move(*inherited);
        return &storage;
    }

    // Resolve `paramName` against a single frame's bindings.
    //
    // Precedence:
    //   1. frame.typeArgBindings (method/free-fn generic bindings staged
    //      by BIND_TYPE_ARGS) — innermost-wins.
    //   2. the bindings a lambda keeps from the function that made it.
    //   3. frame.getThisInstanceRaw()->getGenericTypeBindings() (class-
    //      level reified bindings on the receiver), seen from the class that
    //      declares the running method.
    //
    // Returns the concrete type name, or null if no binding for `paramName`
    // exists in any source. It points into the frame's bindings (a copy per
    // type test cost 15%), or to `storage` for a name that had to be composed:
    // use it before the frame ends.
    inline const std::string* resolveTypeParamInFrame(
        const CallFrame& frame,
        const std::string& paramName,
        std::string& storage)
    {
        if (frame.typeArgBindings)
        {
            if (const auto* bound = findTypeArg(*frame.typeArgBindings, paramName))
            {
                return bound;
            }
        }
        if (frame.originatingLambda && frame.originatingLambda->typeArgBindings)
        {
            if (const auto* bound = findTypeArg(*frame.originatingLambda->typeArgBindings, paramName))
            {
                return bound;
            }
        }
        const auto* receiver = frame.getThisInstanceRaw();
        return receiver ? resolveTypeParamOfReceiver(*receiver, frame.definingClassName, paramName, storage) : nullptr;
    }

    // The same for the code that made `lambda`, as it was then.
    inline const std::string* resolveTypeParamInLambda(
        const BytecodeLambda& lambda,
        const std::string& paramName,
        std::string& storage)
    {
        if (lambda.typeArgBindings)
        {
            if (const auto* bound = findTypeArg(*lambda.typeArgBindings, paramName))
            {
                return bound;
            }
        }
        return lambda.capturedThis
            ? resolveTypeParamOfReceiver(*lambda.capturedThis, lambda.creatingClassName, paramName, storage) : nullptr;
    }

    // MYT-630: the explicit type arguments of an instance-method call are
    // staged by position ("#0", "#1", ...): which method runs is decided at
    // run time, and it may name its type parameters differently from the
    // interface or base method the compiler saw (`<A> isA` implementing
    // `<T> isA`). When the callee's frame takes them they are renamed to the
    // callee's own parameter names. A site stages all by position or all by
    // name; a map staged by name (static calls, functions, constructors,
    // programs compiled before MYT-630) is left as it is.
    inline std::string positionalTypeArgKey(size_t index)
    {
        return "#" + std::to_string(index);
    }

    inline bool hasPositionalTypeArgs(const TypeArgMap& staged)
    {
        return std::any_of(staged.begin(), staged.end(),
                           [](const auto& entry) { return !entry.first.empty() && entry.first[0] == '#'; });
    }

    // Renames "#i" to calleeTypeParameters[i]. Positions the callee does not
    // declare are dropped, and so is everything when the callee is unknown or
    // not generic: nothing the call staged may stay visible under a "#" name.
    inline void bindPositionalTypeArgs(TypeArgMap& staged, const std::vector<std::string>* calleeTypeParameters)
    {
        if (!hasPositionalTypeArgs(staged))
        {
            return;
        }
        std::vector<TypeArgMap::node_type> renamed;
        if (calleeTypeParameters)
        {
            renamed.reserve(calleeTypeParameters->size());
            for (size_t i = 0; i < calleeTypeParameters->size(); ++i)
            {
                auto node = staged.extract(positionalTypeArgKey(i));
                if (!node.empty())
                {
                    node.key() = (*calleeTypeParameters)[i];
                    renamed.push_back(std::move(node));
                }
            }
        }
        staged.clear();
        for (auto& node : renamed)
        {
            staged.insert(std::move(node));
        }
    }

    // "T" or "Box", not "Box<T>" or "T[]".
    inline bool isBareTypeName(const std::string& typeText)
    {
        return !typeText.empty() && std::all_of(typeText.begin(), typeText.end(), [](char c) {
            return std::isalnum(static_cast<unsigned char>(c)) || c == '_';
        });
    }

    // The type `marked` ("Box<#T>", see TYPE_PARAMETER_MARK) names, with what
    // `bound(name, storage)` answers put in for each marked name. A parameter
    // that nothing binds is an unknown argument.
    template <typename Lookup>
    std::string replaceMarkedNames(const std::string& marked, Lookup&& bound)
    {
        std::string type;
        type.reserve(marked.size());
        std::string storage;
        size_t at = 0;
        for (size_t mark = marked.find(bytecode::TYPE_PARAMETER_MARK); mark != std::string::npos;
             mark = marked.find(bytecode::TYPE_PARAMETER_MARK, at))
        {
            type.append(marked, at, mark - at);
            at = mark + 1;
            while (at < marked.size() &&
                   (std::isalnum(static_cast<unsigned char>(marked[at])) || marked[at] == '_'))
            {
                ++at;
            }
            const std::string* argument = bound(marked.substr(mark + 1, at - mark - 1), storage);
            type += argument ? *argument : UNKNOWN_TYPE_ARGUMENT;
        }
        return type.append(marked, at, std::string::npos);
    }

    // The same for the code that runs in the top frame of `callStack`.
    inline std::string bindMarkedType(const std::string& marked, const std::vector<CallFrame>& callStack)
    {
        return replaceMarkedNames(marked, [&callStack](const std::string& name, std::string& storage) {
            return callStack.empty() ? nullptr : resolveTypeParamInFrame(callStack.back(), name, storage);
        });
    }

    // MYT-603: a ForwardFromCaller type argument, seen from the caller, whose
    // frame is still on top. nullopt for a parameter alone ("T") that nothing
    // binds: the binding is then left out, so the callee's T is unbound too.
    inline std::optional<std::string> resolveForwardedTypeArg(const std::vector<CallFrame>& callStack,
                                                              const std::string& rawValue)
    {
        if (!isBareTypeName(rawValue))
        {
            return bindMarkedType(rawValue, callStack);
        }
        std::string storage;
        const auto* bound = callStack.empty() ? nullptr : resolveTypeParamInFrame(callStack.back(), rawValue, storage);
        return bound ? std::optional<std::string>(*bound) : std::nullopt;
    }

    // MYT-612: the type arguments an object created as `new Box<T>()` records:
    // what T is in the creating frame, so the object is a Box<Int> where T is
    // Int. Only the top frame is consulted, as for BIND_TYPE_ARGS.
    using CreationTypeArgs = std::unordered_map<std::string, std::string>;

    inline void resolveCreationTypeArgs(CreationTypeArgs& bindings, const std::vector<CallFrame>& callStack)
    {
        for (auto& [parameter, argument] : bindings)
        {
            if (argument.find(bytecode::TYPE_PARAMETER_MARK) != std::string::npos)
            {
                argument = bindMarkedType(argument, callStack);
            }
        }
    }

    // resolveCreationTypeArgs for bindings that must stay unchanged (the JIT's per-site
    // cache): a resolved copy only when an argument names a type parameter,
    // so a creation with concrete arguments (`new Box<Int>()`) copies
    // nothing (a per-creation copy cost box_unbox_hot 23%).
    inline std::optional<CreationTypeArgs> resolvedCreationTypeArgs(const CreationTypeArgs& bindings,
                                                                     const std::vector<CallFrame>& callStack)
    {
        const bool isOpen = std::any_of(bindings.begin(), bindings.end(), [](const auto& binding) {
            return binding.second.find(bytecode::TYPE_PARAMETER_MARK) != std::string::npos;
        });
        if (!isOpen)
        {
            return std::nullopt;
        }
        std::optional<CreationTypeArgs> resolved(bindings);
        resolveCreationTypeArgs(*resolved, callStack);
        return resolved;
    }

    // The element type `new T[n]` creates in the running call, spelled as
    // `new Apple[n]` spells it (no `?`): `written` or `storage`.
    inline const std::string& createdElementType(const std::string& written, const std::vector<CallFrame>& callStack,
                                                 std::string& storage)
    {
        using ::types::TypeConversionUtils;
        if (written.find(bytecode::TYPE_PARAMETER_MARK) == std::string::npos)
        {
            return written;
        }
        storage = bindMarkedType(written, callStack);
        if (storage.find('?') != std::string::npos)
        {
            storage = TypeConversionUtils::stripNullable(TypeConversionUtils::eraseNullableArguments(storage));
        }
        return storage;
    }
}

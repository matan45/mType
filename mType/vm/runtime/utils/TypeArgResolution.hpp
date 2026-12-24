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

    inline const std::string* findTypeArg(const TypeArgMap& bindings, const std::string& paramName)
    {
        const auto it = bindings.find(paramName);
        return it == bindings.end() || it->second.empty() ? nullptr : &it->second;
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

    // MYT-603: resolve a ForwardFromCaller type argument against the caller's
    // frame. A bare name ("T") resolves like resolveTypeParamInFrame. In a
    // composite ("T[]", "Bx<T>", "Pair<T, Tag>") every identifier bound in
    // the frame is replaced and everything else, spacing included, is kept,
    // so `inner<T[]>` from a caller with T = Num binds "Num[]".
    //
    // Returns nullopt for an unbound bare name: the binding is then left out
    // rather than staged as the literal "T", which would shadow the callee's
    // own frame walk and make `(U) x` cast to a class named "T".
    inline std::optional<std::string> resolveForwardedTypeArg(
        const CallFrame& frame,
        const std::string& rawValue)
    {
        auto isIdentifierChar = [](char c) {
            return std::isalnum(static_cast<unsigned char>(c)) || c == '_';
        };

        if (isBareTypeName(rawValue))
        {
            std::string storage;
            const auto* bound = resolveTypeParamInFrame(frame, rawValue, storage);
            return bound ? std::optional<std::string>(*bound) : std::nullopt;
        }

        std::string out;
        out.reserve(rawValue.size());
        std::string token;
        std::string storage;
        auto flush = [&]() {
            if (token.empty()) return;
            const auto* resolved = resolveTypeParamInFrame(frame, token, storage);
            out += resolved ? *resolved : token;
            token.clear();
        };
        for (char c : rawValue)
        {
            if (isIdentifierChar(c))
            {
                token += c;
                continue;
            }
            flush();
            out += c;
        }
        flush();
        return out;
    }

    // MYT-612: the type arguments an object created as `new Box<T>()` records.
    // An argument naming a type parameter of the creating frame (a generic
    // function's BIND_TYPE_ARGS bindings, or the receiver's class bindings)
    // takes that frame's binding, so the object is a Box<Int> where T is Int;
    // it recorded the name T, which isClassOf could not compare (casts and
    // array stores let it through as unknown). A name the frame does not bind
    // keeps its spelling: the argument stays unknown. Only the top frame is
    // consulted, as for BIND_TYPE_ARGS.
    using CreationTypeArgs = std::unordered_map<std::string, std::string>;

    // The frame that can bind a creation's type parameters, or null when the
    // top frame binds none (the common case: no work at all).
    inline const CallFrame* bindingFrame(const std::vector<CallFrame>& callStack)
    {
        if (callStack.empty())
        {
            return nullptr;
        }
        const CallFrame& frame = callStack.back();
        const auto* thisInstance = frame.getThisInstanceRaw();
        const bool binds = (frame.typeArgBindings && !frame.typeArgBindings->empty()) ||
                           (frame.originatingLambda && frame.originatingLambda->typeArgBindings) ||
                           (thisInstance && !thisInstance->getGenericTypeBindings().empty()) ||
                           isInheritedCode(thisInstance, frame.definingClassName);
        return binds ? &frame : nullptr;
    }

    inline void resolveCreationTypeArgs(CreationTypeArgs& bindings, const std::vector<CallFrame>& callStack)
    {
        const CallFrame* frame = bindings.empty() ? nullptr : bindingFrame(callStack);
        if (!frame)
        {
            return;
        }
        for (auto& [param, raw] : bindings)
        {
            if (auto resolved = resolveForwardedTypeArg(*frame, raw))
            {
                raw = std::move(*resolved);
            }
        }
    }

    // The element type `new T[n]` creates in the running call, spelled as
    // `new Apple[n]` spells it (no `?`): `written`, a binding or `storage`.
    inline const std::string& createdElementType(const std::string& written, const std::vector<CallFrame>& callStack,
                                                 std::string& storage)
    {
        using ::types::TypeConversionUtils;
        const CallFrame* frame = TypeConversionUtils::stringToValueType(written) == value::ValueType::OBJECT
                                     ? bindingFrame(callStack) : nullptr;
        if (!frame)
        {
            return written;
        }
        const std::string* bound = nullptr;
        if (isBareTypeName(written))
        {
            bound = resolveTypeParamInFrame(*frame, written, storage);
        }
        else if (auto composed = resolveForwardedTypeArg(*frame, written))
        {
            storage = std::move(*composed);
            bound = &storage;
        }
        if (bound && bound->find('?') != std::string::npos)
        {
            storage = TypeConversionUtils::stripNullable(TypeConversionUtils::eraseNullableArguments(*bound));
            bound = &storage;
        }
        return bound ? *bound : written;
    }

    // resolveCreationTypeArgs for bindings that must stay unchanged (the JIT's per-site
    // cache): a resolved copy only when an argument takes a frame binding,
    // so a creation with concrete arguments (`new Box<Int>()`) copies
    // nothing (a per-creation copy cost box_unbox_hot 23%).
    inline std::optional<CreationTypeArgs> resolvedCreationTypeArgs(const CreationTypeArgs& bindings,
                                                                     const std::vector<CallFrame>& callStack)
    {
        const CallFrame* frame = bindings.empty() ? nullptr : bindingFrame(callStack);
        if (!frame)
        {
            return std::nullopt;
        }
        std::optional<CreationTypeArgs> copy;
        for (const auto& [param, raw] : bindings)
        {
            auto resolved = resolveForwardedTypeArg(*frame, raw);
            if (resolved && *resolved != raw)
            {
                if (!copy)
                {
                    copy = bindings;
                }
                (*copy)[param] = std::move(*resolved);
            }
        }
        return copy;
    }
}

#include "NativeObjectMethods.hpp"
#include <cstdint>
#include <string>
#include "../../../value/ObjectInstance.hpp"
#include "../../../value/ValueObject.hpp"
#include "../../../value/HashUtils.hpp"
#include "../../../services/ScriptAPI.hpp"

namespace vm::runtime::utils
{
    namespace
    {
        constexpr std::string_view kToString = "toString";
        constexpr std::string_view kEquals = "equals";
        constexpr std::string_view kHashCode = "hashCode";
        constexpr std::string_view kGetClass = "getClass";

        int64_t contentHash(const runtimeTypes::klass::ObjectInstance& instance)
        {
            return ::value::hashutils::stringHash(instance.getContentHash());
        }
    }

    bool NativeObjectMethods::isObjectMethodName(std::string_view simpleName) noexcept
    {
        return simpleName == kToString || simpleName == kEquals ||
               simpleName == kHashCode || simpleName == kGetClass;
    }

    bool NativeObjectMethods::defaultEquals(const runtimeTypes::klass::ObjectInstance& instance,
                                            std::span<const value::Value> args)
    {
        // Content-based equality: two instances of the same class with equal
        // field values compare equal (implicitObjectInheritance.mt,
        // objectEqualsNull.mt). `==` stays reference-only for objects
        // (objectIdentity.mt); user overrides customize further.
        if (args.empty()) {
            return false;
        }
        const value::Value& other = args[0];
        // MYT-208: STACK_OBJECT arguments are objects too.
        if (value::isAnyObject(other)) {
            auto* otherPtr = value::asObjectInstanceRaw(other);
            return otherPtr != nullptr && instance.contentEquals(*otherPtr);
        }
        // MYT-570: a value-class argument. Before, this returned false, so a
        // value class without its own equals was never equal to anything.
        if (value::isValueObject(other)) {
            auto otherObj = value::asValueObject(other);
            return otherObj != nullptr && instance.contentEquals(*otherObj);
        }
        return false;
    }

    bool NativeObjectMethods::tryInvoke(const value::Value& receiverValue,
                                        const runtimeTypes::klass::ObjectInstance& instance,
                                        std::string_view simpleName,
                                        std::span<const value::Value> args,
                                        const std::shared_ptr<environment::Environment>& environment,
                                        VirtualMachine* vm,
                                        const bytecode::BytecodeProgram* program,
                                        value::Value& out)
    {
        if (simpleName == kToString) {
            out = value::Value(instance.getClassDefinition()->getName() + "@" +
                               std::to_string(contentHash(instance)));
            return true;
        }
        if (simpleName == kEquals) {
            out = value::Value(defaultEquals(instance, args));
            return true;
        }
        if (simpleName == kHashCode) {
            out = value::Value(contentHash(instance));
            return true;
        }
        if (simpleName == kGetClass) {
            // MYT-42: language-side obj.getClass() and native
            // ScriptAPI::getClass are one code path. Passing the original
            // receiver Value keeps OBJECT and STACK_OBJECT receivers working
            // without re-boxing (MYT-208).
            services::ScriptAPI api(environment, vm, program);
            out = api.getClass(receiverValue).asValue();
            return true;
        }
        return false;
    }
}

#include "LoopSource.hpp"
#include "ArrayErrorMessages.hpp"
#include "ErrorLocationHelper.hpp"
#include "ListIteration.hpp"
#include "NullAccessMessages.hpp"
#include "NullCheckUtils.hpp"
#include "RuntimeSubtypeChecker.hpp"
#include "../../../constants/StdlibContract.hpp"
#include "../../../environment/Environment.hpp"
#include "../../../environment/registry/ClassDefinition.hpp"
#include "../../../environment/registry/ClassRegistry.hpp"
#include "../../../value/ObjectInstance.hpp"
#include "../../../value/ObjectInstancePool.hpp"
#include "../../../value/ValueObject.hpp"

namespace vm::runtime::utils
{
    namespace stdlib = ::constants::stdlib;

    namespace
    {
        bool isArray(const value::Value& source)
        {
            return value::isNativeArray(source) || value::isFlatMultiArray(source) ||
                   value::isSparseMultiArray(source);
        }

        bool isIterable(const value::Value& source, const environment::Environment* env)
        {
            const runtimeTypes::klass::ClassDefinition* classDef = nullptr;
            if (value::isAnyObject(source))
            {
                classDef = value::asObjectInstanceRaw(source)->getClassDefinitionRaw();
            }
            else if (value::isValueObject(source))
            {
                classDef = value::asValueObject(source)->getClassDefinitionRaw();
            }
            return classDef &&
                   RuntimeSubtypeChecker::isInstance(*classDef, classDef->getName(), stdlib::iterable::NAME, env);
        }

        // An ArrayIteratorHelper over the array. Its fields are set here, which
        // is what its constructor would do. Null when the class is not loaded.
        value::Value iteratorOverArray(const value::Value& array, const environment::Environment& env)
        {
            const auto helperClass = env.getClassRegistry()->findClass(stdlib::arrayIteratorHelper::NAME);
            if (!helperClass)
            {
                return value::Value(nullptr);
            }
            auto iterator = value::ObjectInstancePool::getInstance().acquire(helperClass);
            iterator->setField(stdlib::arrayIteratorHelper::ARRAY, array);
            iterator->setField(stdlib::arrayIteratorHelper::INDEX, static_cast<int64_t>(0));
            return value::Value(iterator);
        }
    }

    std::optional<value::Value> LoopSource::open(const value::Value& source, uint64_t kind,
                                                 const bytecode::BytecodeProgram* program, size_t ip,
                                                 const std::shared_ptr<environment::Environment>& env)
    {
        // Whatever the compiler knew: an unassigned field is null.
        if (isNullValue(source))
        {
            ErrorLocationHelper::throwUserExceptionAt(program, ip, env, "NullPointerException",
                                                      NullAccessMessages::iteration());
        }
        if (kind == LIST && !ListIteration::overridesIterator(source))
        {
            return value::Value(nullptr);
        }
        if (isArray(source))
        {
            value::Value iterator = iteratorOverArray(source, *env);
            if (value::isNullType(iterator))
            {
                ErrorLocationHelper::throwUserExceptionAt(
                    program, ip, env, "UnsupportedOperationException",
                    "Cannot iterate over an array of an unknown type: import lib/iterators/ArrayIteratorHelper.mt");
            }
            return iterator;
        }
        if (kind == UNTYPED && !isIterable(source, env.get()))
        {
            ErrorLocationHelper::throwUserExceptionAt(program, ip, env, "ClassCastException",
                                                      ArrayErrorMessages::notIterable(source));
        }
        return std::nullopt;
    }
}

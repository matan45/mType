#pragma once

namespace circularDependency
{
    enum class DependencyType
    {
        GENERIC_SUBSTITUTION,
        IMPORT_CHAIN,
        METHOD_OVERLOAD,
        STATIC_FIELD_INITIALIZATION,
        LIBRARY_DEPENDENCY
    };
}
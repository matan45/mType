#pragma once
#include <string>
#include <string_view>

namespace vm::compiler::types
{
    /**
     * How a type is written whose type arguments are left out: the `K<>` of
     * `new K<>(dog)`. It is the type of the object only while nothing says
     * what they are.
     */
    class DiamondSpelling
    {
    public:
        static bool isDiamond(const std::string& type) { return type.ends_with(MARK); }

        // Also `List<K<>>`.
        static bool isIn(const std::string& type) { return type.find(MARK) != std::string::npos; }

        static std::string of(const std::string& className) { return className + std::string(MARK); }

    private:
        static constexpr std::string_view MARK = "<>";
    };
}

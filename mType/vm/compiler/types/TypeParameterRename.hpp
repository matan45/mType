#pragma once
#include <cstddef>
#include <string>
#include <string_view>

namespace vm::compiler::types
{
    /**
     * A type parameter of a called method whose name the caller uses for
     * another type: `<T> f(Box<T> box) { box.map(x); }` with a `<T> map` has
     * two types T. The one of the method gets another name while the call is
     * compiled; messages show the declared one. So does one that the call does
     * not bind, in what is expected of an argument: it is no type here.
     */
    class TypeParameterRename
    {
    public:
        static std::string apply(const std::string& name) { return name + std::string(MARK); }

        static bool isIn(const std::string& text) { return text.find(MARK) != std::string::npos; }

        static std::string undo(std::string text)
        {
            for (size_t at = text.find(MARK); at != std::string::npos; at = text.find(MARK, at))
            {
                text.erase(at, MARK.size());
            }
            return text;
        }

    private:
        static constexpr std::string_view MARK = "_of_callee";
    };
}

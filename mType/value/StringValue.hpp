#pragma once
#include <string>
#include <utility>
#include "StringPool.hpp"
#include "ValueType.hpp"

namespace value
{
    // `text` as a script string: pooled, or a string of its own when the pool
    // does not take it. StringPool::intern gives an empty handle for a text
    // longer than MAX_INTERN_LENGTH, so its result alone must not become a
    // Value: every string over 1024 characters would read "".
    inline Value stringValue(const std::string& text)
    {
        InternedString interned = StringPool::getInstance().intern(text);
        return interned.empty() ? Value(text) : Value(std::move(interned));
    }

    inline Value stringValue(std::string&& text)
    {
        // intern moves from `text` only when it pools it.
        InternedString interned = StringPool::getInstance().intern(std::move(text));
        return interned.empty() ? Value(std::move(text)) : Value(std::move(interned));
    }
}

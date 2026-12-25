#include "RecordedType.hpp"
#include <cstddef>
#include <utility>
#include <vector>
#include "TypeConversionUtils.hpp"
#include "../ast/GenericType.hpp"

namespace types
{
    namespace
    {
        // The value types a record names directly. Anything else is a class,
        // an interface, a type parameter or an array, which source
        // registration types as OBJECT (GenericTypeConversionUtils).
        bool namedValueType(const std::string& name, value::ValueType& out)
        {
            static const std::pair<const char*, value::ValueType> kNames[] = {
                {"int", value::ValueType::INT},       {"float", value::ValueType::FLOAT},
                {"bool", value::ValueType::BOOL},     {"string", value::ValueType::STRING},
                {"void", value::ValueType::VOID},     {"null", value::ValueType::NULL_TYPE},
                {"lambda", value::ValueType::LAMBDA}, {"array", value::ValueType::ARRAY},
            };
            for (const auto& [text, type] : kNames)
            {
                if (name == text)
                {
                    out = type;
                    return true;
                }
            }
            return false;
        }

        // Reads `Name`, `Name<A, B>` and `X[]...` into the shape
        // TypeConversionBridge builds from the declared type. The `?` of a type
        // argument or an array element belongs to the type, the outermost one is
        // dropped.
        class Reader
        {
        public:
            explicit Reader(const std::string& text) : text(text) {}

            UnifiedTypePtr read()
            {
                auto type = readType();
                skipSpaces();
                return pos == text.size() ? type : nullptr;  // not a recorded type
            }

        private:
            const std::string& text;
            size_t pos = 0;
            bool nullable = false;  // the type readType has just read ends with a `?`

            void skipSpaces()
            {
                while (pos < text.size() && (text[pos] == ' ' || text[pos] == '?'))
                {
                    ++pos;
                }
            }

            bool atNullable() const
            {
                return pos < text.size() && text[pos] == '?';
            }

            bool take(char expected)
            {
                skipSpaces();
                if (pos < text.size() && text[pos] == expected)
                {
                    ++pos;
                    return true;
                }
                return false;
            }

            std::string readName()
            {
                skipSpaces();
                const size_t start = pos;
                while (pos < text.size() && text[pos] != '<' && text[pos] != '>' && text[pos] != ',' &&
                       text[pos] != '[' && text[pos] != ']' && text[pos] != ' ' && text[pos] != '?')
                {
                    ++pos;
                }
                return text.substr(start, pos - start);
            }

            UnifiedTypePtr readType()
            {
                const std::string name = readName();
                if (name.empty())
                {
                    return nullptr;
                }
                nullable = atNullable();
                std::vector<UnifiedTypePtr> arguments;
                if (take('<'))
                {
                    do
                    {
                        auto argument = readType();
                        if (!argument)
                        {
                            return nullptr;
                        }
                        arguments.push_back(nullable ? argument->makeNullable() : argument);
                    } while (take(','));
                    if (!take('>'))
                    {
                        return nullptr;
                    }
                    nullable = atNullable();
                }
                auto type = named(name, std::move(arguments));
                while (type && take('['))
                {
                    if (nullable) type = type->makeNullable();
                    type = take(']') ? UnifiedType::arrayOf(type) : nullptr;
                    nullable = atNullable();
                }
                return type;
            }

            static UnifiedTypePtr named(const std::string& name, std::vector<UnifiedTypePtr> arguments)
            {
                value::ValueType valueType;
                if (arguments.empty() && namedValueType(name, valueType))
                {
                    switch (valueType)
                    {
                    case value::ValueType::VOID: return UnifiedType::voidType();
                    case value::ValueType::NULL_TYPE: return UnifiedType::nullType();
                    case value::ValueType::LAMBDA: return UnifiedType::lambdaType();
                    case value::ValueType::ARRAY: return UnifiedType::arrayOf(UnifiedType::classType("Object"));
                    default: return UnifiedType::primitive(valueType);
                    }
                }
                if (name == "Array" && arguments.size() == 1)
                {
                    return UnifiedType::arrayOf(arguments.front());
                }
                // A name without arguments is held as a type parameter (the
                // bridge's rule for an identifier, a class name included).
                return arguments.empty() ? UnifiedType::genericParam(name)
                                         : UnifiedType::classType(name, std::move(arguments));
            }
        };

        bool hasArraySuffix(const std::string& recorded)
        {
            return recorded.size() >= 2 && recorded.compare(recorded.size() - 2, 2, "[]") == 0;
        }
    }

    std::string RecordedType::of(const ast::GenericType* declared, value::ValueType fallback)
    {
        if (!declared)
        {
            return TypeConversionUtils::getTypeDisplayName(fallback);
        }
        const std::string written = TypeConversionUtils::stripNullable(declared->toString());
        // A declared type without a name ("unknown": an untyped array or
        // lambda) is recorded by its value type, as before.
        if (written.empty() || written.find("unknown") != std::string::npos)
        {
            return TypeConversionUtils::getTypeDisplayName(fallback);
        }
        return written;
    }

    bool RecordedType::isTyped(const std::string& recorded)
    {
        return !recorded.empty() && recorded != "object" && recorded != "unknown";
    }

    value::ValueType RecordedType::valueType(const std::string& recorded)
    {
        value::ValueType named;
        return namedValueType(TypeConversionUtils::stripNullable(recorded), named) ? named : value::ValueType::OBJECT;
    }

    value::ParameterType RecordedType::parameterType(const std::string& recorded)
    {
        const std::string name = TypeConversionUtils::stripNullable(recorded);
        value::ValueType named;
        if (namedValueType(name, named))
        {
            return value::ParameterType(named);
        }
        if (!isTyped(name))
        {
            return value::ParameterType(value::ValueType::OBJECT);
        }
        return hasArraySuffix(name) ? value::ParameterType::forArray(name) : value::ParameterType::forClass(name);
    }

    UnifiedTypePtr RecordedType::unifiedType(const std::string& recorded)
    {
        if (!isTyped(recorded))
        {
            return nullptr;
        }
        return Reader(recorded).read();
    }
}

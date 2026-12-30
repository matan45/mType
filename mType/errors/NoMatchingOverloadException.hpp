#pragma once
#include "TypeException.hpp"
#include <cstddef>
#include <string>
#include <vector>

namespace errors
{
    /**
     * Exception thrown when no overload matches the provided arguments
     */
    class NoMatchingOverloadException : public TypeException
    {
    private:
        std::string methodName;
        std::vector<std::string> availableSignatures;
        std::vector<std::string> argumentTypes;
        std::string reason;  // empty when the types say it

        static std::string formatMessage(
            const std::string& name,
            const std::vector<std::string>& available,
            const std::vector<std::string>& argTypes,
            const std::string& reason)
        {
            std::string message = "no matching overload for call to '" + name + "' with arguments (";

            // Format argument types
            for (size_t i = 0; i < argTypes.size(); ++i) {
                if (i > 0) message += ", ";
                message += argTypes[i];
            }
            message += ")";
            if (!reason.empty()) message += ": " + reason;
            message += ".";

            // List available overloads
            if (!available.empty()) {
                message += "\n\nAvailable overloads:\n";
                for (size_t i = 0; i < available.size(); ++i) {
                    message += "  " + std::to_string(i + 1) + ". " + name + "(" + available[i] + ")\n";
                }
            } else {
                message += "\n\nNo overloads of '" + name + "' are defined.";
            }

            return message;
        }

        static std::string refusedNull(size_t position)
        {
            return "argument " + std::to_string(position + 1) + " may be null, and no overload takes null there";
        }

        static std::string joined(const std::vector<std::string>& reasons)
        {
            std::string text;
            for (const auto& reason : reasons) text += (text.empty() ? "" : "; ") + reason;
            return text;
        }

    public:
        explicit NoMatchingOverloadException(
            const std::string& name,
            const std::vector<std::string>& available,
            const std::vector<std::string>& argTypes,
            const SourceLocation& loc = SourceLocation())
            : TypeException(formatMessage(name, available, argTypes, ""), loc),
              methodName(name),
              availableSignatures(available),
              argumentTypes(argTypes)
        {
        }

        // MYT-750: the overloads fit, but for the null that the argument at the
        // position `nullArgument` may be.
        NoMatchingOverloadException(
            const std::string& name,
            const std::vector<std::string>& available,
            const std::vector<std::string>& argTypes,
            size_t nullArgument,
            const SourceLocation& loc)
            : TypeException(formatMessage(name, available, argTypes, refusedNull(nullArgument)), loc),
              methodName(name),
              availableSignatures(available),
              argumentTypes(argTypes),
              reason(refusedNull(nullArgument))
        {
        }

        // Why overloads that the arguments fit are none; the types say the rest.
        NoMatchingOverloadException(
            const std::string& name,
            const std::vector<std::string>& available,
            const std::vector<std::string>& argTypes,
            const std::vector<std::string>& reasons,
            const SourceLocation& loc)
            : TypeException(formatMessage(name, available, argTypes, joined(reasons)), loc),
              methodName(name),
              availableSignatures(available),
              argumentTypes(argTypes),
              reason(joined(reasons))
        {
        }

        // Getters for additional context
        const std::string& getMethodName() const { return methodName; }
        const std::vector<std::string>& getAvailableSignatures() const { return availableSignatures; }
        const std::string& getReason() const { return reason; }
        const std::vector<std::string>& getArgumentTypes() const { return argumentTypes; }
    };
}

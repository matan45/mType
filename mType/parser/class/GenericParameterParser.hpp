#pragma once
#include "../core/IParser.hpp"
#include "../TokenStream.hpp"
#include "../ParseContext.hpp"
#include "../../ast/GenericTypeParameter.hpp"
#include "../core/BaseParser.hpp"
#include <vector>
#include <string>
#include <unordered_set>

namespace parser
{
    class GenericParameterParser : public core::BaseParser
    {
    public:
        explicit GenericParameterParser(TokenStream& stream, ParseContext& ctx);

        std::unique_ptr<ASTNode> parse() override;
        bool canParse(const TokenStream& stream) const override;

        // Public methods for coordinated parsing
        std::vector<GenericTypeParameter> parseGenericTypeParameters();
        GenericTypeParameter parseGenericTypeParameter();

        /// Parses a full declaration-site type parameter list `< ... >`.
        /// Precondition: the current token is `<`. The closer goes through
        /// TokenStream::expectGreaterForGeneric, so a `>>` token that also
        /// closes the last parameter's bound (`<K extends Comparable<K>>`) is
        /// handled (MYT-593).
        std::vector<GenericTypeParameter> parseDelimitedTypeParameters();

    private:
        // Appends `parsed`, or adds its bound to the parameter of that name.
        static void addParameter(std::vector<GenericTypeParameter>& parameters, const GenericTypeParameter& parsed);
        static std::string severalBoundsHint(const std::string& paramName);
        std::string parseNestedGenericConstraint();
        void validateGenericParameterName(const std::string& paramName);
        void validateNoCircularDependencies(const std::vector<GenericTypeParameter>& parameters);
        bool hasCircularDependency(
            const std::string& paramName,
            const std::vector<GenericTypeParameter>& parameters,
            std::unordered_set<std::string>& visited,
            std::unordered_set<std::string>& recursionStack);
        static std::vector<std::string> extractTypeParameters(
            const std::string& constraint,
            const std::vector<GenericTypeParameter>& parameters);
    };
}

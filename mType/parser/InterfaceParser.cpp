#include "InterfaceParser.hpp"
#include <cstddef>
#include "ParserConstants.hpp"
#include "ParserContextState.hpp"
#include "class/GenericParameterParser.hpp"
#include "TypeParser.hpp"
#include "utilities/ParserUtils.hpp"
#include "utilities/NameValidator.hpp"
#include "utilities/ParameterParser.hpp"
#include "utilities/AccessModifierParser.hpp"
#include "utilities/VisibilityParser.hpp"
#include "utilities/AnnotationParser.hpp"
#include "utilities/AsyncValidator.hpp"
#include "../token/TokenType.hpp"
#include "../ast/GenericType.hpp"
#include "../ast/nodes/classes/InterfaceNode.hpp"
#include "../ast/nodes/functions/FunctionNode.hpp"
#include "../ast/nodes/statements/BlockNode.hpp"
#include "../errors/MissingSemicolonException.hpp"
#include "../errors/ParseException.hpp"
#include "../errors/DuplicateDeclarationException.hpp"

namespace parser
{
    using namespace ast::nodes::classes;
    using namespace ast::nodes::functions;
    using namespace ast::nodes::statements;
    using namespace token;
    using namespace errors;
    using namespace parser::utilities;

    InterfaceParser::InterfaceParser(TokenStream& stream, ParseContext& ctx)
        : BaseParser(stream, ctx)
    {
    }

    InterfaceParser::~InterfaceParser() = default;

    std::unique_ptr<ASTNode> InterfaceParser::parse()
    {
        return parseInterface();
    }

    bool InterfaceParser::canParse(const TokenStream& stream) const
    {
        TokenType current = stream.current().type;
        // Check for optional visibility modifiers followed by optional 'final' and 'interface'
        return current == TokenType::INTERFACE ||
            current == TokenType::PUBLIC ||
            current == TokenType::PRIVATE ||
            current == TokenType::FINAL;
    }

    std::unique_ptr<InterfaceNode> InterfaceParser::parseInterface()
    {
        // MYT-545: `@X interface I` (StatementTypeDetector routes it here), as
        // ClassParser::parseClass does for classes.
        auto annotations = AnnotationParser::parseAnnotations(tokenStream, &context);

        // Step 1: Validate declaration context
        validateInterfaceDeclarationContext();

        // Step 2: Parse interface header
        std::string interfaceName;
        SourceLocation location;
        VisibilityModifier visibility;
        bool isFinal = false;
        std::vector<GenericTypeParameter> genericParams;

        parseInterfaceHeader(interfaceName, location, visibility, isFinal, genericParams);

        // Step 3: Create interface node and register it. Use the
        // captured `location` (the interface-name token, filled by
        // parseInterfaceHeader) rather than the current token, which by
        // this point points past the header (typically at the extends
        // clause or the opening LBRACE).
        auto interfaceNode = std::make_unique<InterfaceNode>(
            interfaceName, genericParams, location
        );

        // Check for duplicate class/interface name
        if (context.isTypeDeclared(interfaceName))
        {
            // Get the location of the first declaration for better error message
            SourceLocation firstLocation = context.getTypeDeclarationLocation(interfaceName);
            throw DuplicateDeclarationException(
                "interface",
                interfaceName,
                firstLocation,
                location,
                context.isInterfaceDeclared(interfaceName) ? "interface" : "class"
            );
        }

        // Register the interface name with final modifier and location
        context.registerInterface(interfaceName, isFinal, location);

        // Step 4: Parse and validate extends clause
        parseAndValidateExtendsClause(interfaceNode.get(), interfaceName);

        // Step 5: Parse interface body
        parseInterfaceBody(interfaceNode.get());

        // Step 6: Set final attributes and return
        interfaceNode->setFinal(isFinal);
        interfaceNode->setVisibility(visibility);
        for (auto& annotation : annotations)
        {
            interfaceNode->addAnnotation(std::move(annotation));
        }
        return interfaceNode;
    }

    void InterfaceParser::validateInterfaceDeclarationContext()
    {
        // Validate: interfaces cannot be declared inside classes or other interfaces
        if (context.isInsideClassBody())
        {
            throw ParseException("Interface declarations inside class bodies are not allowed.",
                                 tokenStream.current().location);
        }
        if (context.isInsideInterfaceBody())
        {
            throw ParseException("Interface declarations inside interface bodies are not allowed. "
                                 "Nested interfaces are not supported.",
                                 tokenStream.current().location);
        }
        if (context.isInsideFunctionBody())
        {
            throw ParseException("Interface declarations inside function bodies are not allowed. "
                                 "Declare interfaces at file scope.",
                                 tokenStream.current().location);
        }
    }

    void InterfaceParser::parseInterfaceHeader(
        std::string& interfaceName,
        SourceLocation& location,
        VisibilityModifier& visibility,
        bool& isFinal,
        std::vector<GenericTypeParameter>& genericParams)
    {
        // Parse optional visibility modifier (public/private)
        visibility = VisibilityParser::parseVisibilityModifier(tokenStream);

        // Check for optional 'final' keyword
        isFinal = false;
        if (tokenStream.check(TokenType::FINAL))
        {
            isFinal = true;
            tokenStream.advance(); // consume 'final'
        }

        // Consume 'interface' token
        if (tokenStream.current().type != TokenType::INTERFACE)
        {
            throw ParseException("Expected 'interface' keyword", tokenStream.current().location);
        }
        tokenStream.advance();

        // Parse interface name
        if (tokenStream.current().type != TokenType::IDENTIFIER)
        {
            throw ParseException("Expected interface name", tokenStream.current().location);
        }

        interfaceName = std::string(tokenStream.current().stringValue);
        location = tokenStream.current().location;

        // Validate interface name using NameValidator
        NameValidator::validateCapitalizedName(interfaceName, "Interface", location);
        tokenStream.importAliases().requireNotAlias(interfaceName, location);

        tokenStream.advance();

        // Parse optional generic type parameters
        if (tokenStream.current().type == TokenType::LESS)
        {
            GenericParameterParser genericParser(tokenStream, context);
            genericParams = genericParser.parseDelimitedTypeParameters();

            // Validate generic parameter count limit
            if (genericParams.size() > constants::MAX_GENERIC_PARAMETERS)
            {
                throw ParseException(
                    "Interface '" + interfaceName + "' has too many generic parameters (" +
                    std::to_string(genericParams.size()) + "). Maximum allowed: " +
                    std::to_string(constants::MAX_GENERIC_PARAMETERS),
                    location);
            }
        }
    }

    void InterfaceParser::parseAndValidateExtendsClause(
        nodes::classes::InterfaceNode* interfaceNode,
        const std::string& interfaceName)
    {
        if (tokenStream.current().type != TokenType::EXTENDS)
        {
            return; // No extends clause
        }

        tokenStream.advance(); // consume 'extends'

        // Use ParserUtils to parse the interface list
        auto extendedInterfaces = ParserUtils::parseInterfaceList(tokenStream, "extends");

        // Validate each parent interface
        for (const auto& parentInterfaceName : extendedInterfaces)
        {
            // Extract base name without generic parameters for validation
            std::string baseParentName = parentInterfaceName;
            size_t genericStart = parentInterfaceName.find('<');
            if (genericStart != std::string::npos)
            {
                baseParentName = parentInterfaceName.substr(0, genericStart);
            }

            // Check if parent is a declared class
            if (context.isClassDeclared(baseParentName))
            {
                throw ParseException(
                    "Interface '" + interfaceName + "' cannot extend class '" + baseParentName + "'. "
                    "Interfaces can only extend other interfaces.",
                    tokenStream.current().location);
            }

            // Check if parent interface is marked as final
            if (context.isInterfaceFinal(baseParentName))
            {
                throw ParseException(
                    "Interface '" + interfaceName + "' cannot extend final interface '" + baseParentName + "'.",
                    tokenStream.current().location);
            }

            interfaceNode->addExtendedInterface(parentInterfaceName);
        }

        // Check for circular inheritance after validating all parents
        if (!context.registerInterfaceInheritance(interfaceName, extendedInterfaces))
        {
            // Build a simple error message
            std::string parentsStr;
            for (size_t i = 0; i < extendedInterfaces.size(); ++i)
            {
                if (i > 0) parentsStr += ", ";
                parentsStr += extendedInterfaces[i];
            }

            throw ParseException(
                "Circular inheritance detected: Interface '" + interfaceName +
                "' creates a cycle when extending [" + parentsStr + "]",
                tokenStream.current().location);
        }
    }

    void InterfaceParser::parseInterfaceBody(nodes::classes::InterfaceNode* interfaceNode)
    {
        // Expect opening brace
        if (tokenStream.current().type != TokenType::LBRACE)
        {
            throw ParseException("Expected '{' to start interface body",
                                 tokenStream.current().location);
        }
        tokenStream.advance();

        // Set interface context when parsing interface body
        ParserContextState::InterfaceContextGuard interfaceGuard(context.getContextState());

        // Parse method signatures
        while (tokenStream.current().type != TokenType::RBRACE && !tokenStream.isAtEnd())
        {
            // MYT-651: annotations precede the signature and its access
            // modifier, as on a class member (ClassParser::parseClassMembers).
            auto annotations = AnnotationParser::parseAnnotations(tokenStream, &context);

            // Check for access modifiers - validate they are PUBLIC or not present
            if (utilities::AccessModifierParser::isAccessModifier(tokenStream.current().type))
            {
                auto location = tokenStream.current().location;
                ast::AccessModifier modifier = utilities::AccessModifierParser::tokenTypeToAccessModifier(
                    tokenStream.current().type);

                // Validate that interface methods can only be public
                utilities::AccessModifierParser::validateModifierForContext(modifier, true, location);

                tokenStream.advance(); // consume the access modifier
            }

            if (tokenStream.current().type == TokenType::FUNCTION)
            {
                auto methodSignature = parseMethodSignature();
                if (methodSignature)
                {
                    for (auto& annotation : annotations)
                    {
                        methodSignature->addAnnotation(annotation);
                    }
                    interfaceNode->addMethod(std::move(methodSignature));
                }
            }
            else if (!annotations.empty())
            {
                throw ParseException("Annotations must precede an interface method signature",
                                     tokenStream.current().location);
            }
            else
            {
                AsyncValidator::refuseAsyncBeforeFunction(tokenStream);
                throw ParseException("Only function signatures allowed in interfaces",
                                     tokenStream.current().location);
            }
        }

        // Expect closing brace
        if (tokenStream.current().type != TokenType::RBRACE)
        {
            throw ParseException("Expected '}' to end interface body",
                                 tokenStream.current().location);
        }
        tokenStream.advance();
    }

    // ============================================================
    // Method signature (absorbed from InterfaceMethodSignatureParser)
    // ============================================================

    std::unique_ptr<FunctionNode> InterfaceParser::parseMethodSignature()
    {
        if (tokenStream.current().type == TokenType::STATIC)
        {
            throw ParseException("Static methods are not allowed in interfaces", tokenStream.current().location);
        }

        if (tokenStream.current().type != TokenType::FUNCTION)
        {
            throw ParseException("Expected 'function' keyword", tokenStream.current().location);
        }
        tokenStream.advance();

        bool isAsync = false;
        if (tokenStream.current().type == TokenType::ASYNC)
        {
            isAsync = true;
            tokenStream.advance();
        }

        // MYT-593: the shared closer handles a `>>` token that also closes the
        // last parameter's bound (`<K extends Comparable<K>>`, and the spaced
        // `<K extends Comparable<K> >`, which the lexer also turns into `>>`).
        std::vector<ast::GenericTypeParameter> methodGenericParameters;
        if (tokenStream.current().type == TokenType::LESS)
        {
            GenericParameterParser genericParser(tokenStream, context);
            methodGenericParameters = genericParser.parseDelimitedTypeParameters();
        }

        if (tokenStream.current().type != TokenType::IDENTIFIER)
        {
            throw ParseException("Expected method name", tokenStream.current().location);
        }

        std::string methodName = std::string(tokenStream.current().stringValue);
        SourceLocation methodLocation = tokenStream.current().location;
        tokenStream.advance();

        // MYT-651: keep each parameter's annotations (the annotation-aware
        // list, as ClassParser::parseMethod uses).
        auto paramDecls = ParameterParser::parseGenericParameterDeclList(tokenStream, true);
        std::vector<std::pair<std::string, std::shared_ptr<GenericType>>> parameters;
        std::vector<std::vector<std::shared_ptr<ast::nodes::annotations::AnnotationNode>>> parameterAnnotations;
        parameters.reserve(paramDecls.size());
        parameterAnnotations.reserve(paramDecls.size());
        for (auto& declaration : paramDecls)
        {
            parameters.emplace_back(declaration.name, declaration.type);
            parameterAnnotations.push_back(std::move(declaration.annotations));
        }

        std::shared_ptr<GenericType> returnType;
        if (tokenStream.current().type == TokenType::COLON)
        {
            tokenStream.advance();
            returnType = TypeParser::parseGenericType(tokenStream);
        }
        else
        {
            returnType = std::make_shared<GenericType>(ValueType::VOID);
        }

        // MYT-651: an async interface method returns Promise<T>, as a class's does.
        if (isAsync)
        {
            AsyncValidator::validateAsyncReturnType(returnType, tokenStream.location());
        }

        if (tokenStream.current().type != TokenType::SEMICOLON)
        {
            throw errors::MissingSemicolonException(tokenStream.current().location);
        }
        tokenStream.advance();

        auto dummyBody = std::make_shared<BlockNode>(tokenStream.current().location);

        auto methodNode = std::make_unique<FunctionNode>(
            methodName, returnType, parameters, dummyBody,
            std::vector<ast::GenericTypeParameter>{}, false, methodLocation
        );

        methodNode->setGenericTypeParameters(methodGenericParameters);
        methodNode->setIsAsync(isAsync);
        methodNode->setParameterAnnotations(std::move(parameterAnnotations));

        return methodNode;
    }
}

#include "ClassCompiler.hpp"
#include "DiamondTypeArguments.hpp"
#include "ExpectedTypeScope.hpp"
#include "GenericScopeHelper.hpp"
#include "TypedArgumentCompiler.hpp"
#include <cstddef>
#include <cstdint>
#include <unordered_set>
#include "../overload/ConstructorSelector.hpp"
#include "../types/ConstructorAccess.hpp"
#include "../types/DiamondSpelling.hpp"
#include "../validation/CompileTimeValidator.hpp"
#include "../../bytecode/OpCode.hpp"
#include "../../../errors/TypeException.hpp"
#include "../../../errors/AbstractClassException.hpp"
#include "../../../types/TypeConversionUtils.hpp"

namespace vm::compiler::visitors
{
    namespace
    {
        std::unordered_set<std::string> typeParametersOf(const runtimeTypes::klass::ClassDefinition& classDef)
        {
            std::unordered_set<std::string> names;
            for (const auto& parameter : classDef.getGenericParameters())
            {
                names.insert(parameter.name);
            }
            return names;
        }

        // `(K<Animal>) new K<>(dog)`: a constructor that gives the type of the
        // cast comes before all others, although a cast takes any object.
        template <typename Select>
        overload::ConstructorSelector::Choice selectForTarget(CompilerContext& ctx, const Select& select)
        {
            using Place = types::ExpectedTypeContext::Place;
            auto expected = ctx.getCurrentExpectedTypeContext();
            if (expected.isActive && expected.place == Place::CAST_OPERAND)
            {
                expected.place = Place::VALUE;
                const ExpectedTypeScope asValue(ctx, expected);
                try
                {
                    return select();
                }
                catch (const errors::TypeException&)
                {
                    // None gives it.
                }
            }
            return select();
        }
    }

    std::vector<std::string> ClassCompiler::parseAndValidateGenericTypeArguments(
        const std::string& fullClassName,
        const ast::SourceLocation& location)
    {
        std::vector<std::string> typeArguments;

        // Extract base class name
        std::string baseClassName = fullClassName;
        size_t genericStart = fullClassName.find('<');
        if (genericStart != std::string::npos) {
            baseClassName = fullClassName.substr(0, genericStart);
        }

        if (genericStart == std::string::npos) {
            // No type arguments provided - validate that class is not generic
            auto classDef = ctx.env->findClass(baseClassName);
            if (classDef && !classDef->getGenericParameters().empty()) {
                throw errors::TypeException(
                    "Generic class '" + baseClassName + "' requires " +
                    std::to_string(classDef->getGenericParameters().size()) +
                    " type argument(s)",
                    location
                );
            }
            return typeArguments;
        }

        size_t genericEnd = fullClassName.rfind('>');
        if (genericEnd == std::string::npos || genericEnd <= genericStart) {
            throw errors::TypeException(
                "Malformed generic type arguments in class name: " + fullClassName,
                location
            );
        }

        std::string argsStr = fullClassName.substr(genericStart + 1, genericEnd - genericStart - 1);

        // PHASE 4: diamond operator <> for type inference (newDiamond).
        if (argsStr.empty() || (argsStr.find_first_not_of(" \t") == std::string::npos)) {
            return typeArguments;
        }

        // Depth-aware split — handles Container<List<String>, HashMap<Int, String>, HashSet<Int>>.
        size_t start = 0;
        size_t depth = 0;

        for (size_t i = 0; i < argsStr.length(); ++i) {
            if (argsStr[i] == '<') {
                depth++;
            } else if (argsStr[i] == '>') {
                depth--;
            } else if (argsStr[i] == ',' && depth == 0) {
                std::string typeArg = argsStr.substr(start, i - start);
                typeArg.erase(0, typeArg.find_first_not_of(" \t"));
                typeArg.erase(typeArg.find_last_not_of(" \t") + 1);
                if (!typeArg.empty()) {
                    typeArguments.push_back(typeArg);
                }
                start = i + 1;
            }
        }

        std::string lastTypeArg = argsStr.substr(start);
        lastTypeArg.erase(0, lastTypeArg.find_first_not_of(" \t"));
        lastTypeArg.erase(lastTypeArg.find_last_not_of(" \t") + 1);
        if (!lastTypeArg.empty()) {
            typeArguments.push_back(lastTypeArg);
        }

        requireObjectTypeArguments(typeArguments, location);

        auto classDef = ctx.env->findClass(baseClassName);
        if (classDef) {
            const auto& genericParams = classDef->getGenericParameters();

            if (genericParams.empty()) {
                throw errors::TypeException(
                    "Class '" + baseClassName + "' is not generic but used with type arguments",
                    location
                );
            }

            if (typeArguments.size() != genericParams.size()) {
                throw errors::TypeException(
                    "Class '" + baseClassName + "' expects " +
                    std::to_string(genericParams.size()) +
                    " type argument(s) but " + std::to_string(typeArguments.size()) + " provided",
                    location
                );
            }
        }

        return typeArguments;
    }

    const runtimeTypes::klass::ConstructorDefinition* ClassCompiler::selectConstructor(
        const runtimeTypes::klass::ClassDefinition& classDef,
        const std::vector<std::unique_ptr<ast::ASTNode>>& arguments,
        const std::unordered_map<std::string, std::string>& bindings, const ast::SourceLocation& location)
    {
        return overload::ConstructorSelector(ctx, *paramValidator)
            .select(classDef, arguments, bindings, location).constructor;
    }

    void ClassCompiler::emitConstructorArguments(const std::vector<std::unique_ptr<ast::ASTNode>>& arguments,
                                                 const runtimeTypes::klass::ClassDefinition* classDef,
                                                 const runtimeTypes::klass::ConstructorDefinition* constructor,
                                                 const std::unordered_map<std::string, std::string>& bindings)
    {
        std::vector<types::ExpectedParameter> parameters;
        if (classDef && constructor)
        {
            const auto typeParameters = typeParametersOf(*classDef);
            for (const auto& [name, type] : constructor->getParametersWithTypes())
            {
                parameters.push_back(expectedParameter(::types::TypeConversionUtils::getTypeDisplayName(type),
                                                       typeParameters, bindings));
            }
        }
        TypedArgumentCompiler::compile(ctx, arguments, parameters);
    }

    void ClassCompiler::emitNewObjectBytecode(ast::NewNode* node, const NewObject& created)
    {
        auto classDef = ctx.env->findClass(created.type.substr(0, created.type.find('<')));
        bool isValueClass = classDef && classDef->isValueClass();

        const auto& arguments = node->getArguments();
        emitConstructorArguments(arguments, classDef.get(), created.constructor, created.bindings);

        // Store the FULL class name including generics (e.g., "Box<Int>"),
        // without a nested `?`: `Box<Int?>` is no other type at run time.
        size_t classNameIndex = ctx.program.getConstantPool().addString(
            markTypeParameters(ctx, ::types::TypeConversionUtils::eraseNullableArguments(created.type)));

        std::vector<uint64_t> operands{classNameIndex, arguments.size()};
        if (classDef)
        {
            overload::ConstructorSelector::appendSignature(ctx, operands, *classDef, created.constructor);
        }

        if (isValueClass) {
            ctx.emitter.emitWithLocation(bytecode::OpCode::NEW_VALUE_OBJECT, operands, node);
            ctx.emitter.emitWithLocation(bytecode::OpCode::OBJECT_TO_VALUE, node);
        } else {
            // MYT-134: escape analysis may have flagged this allocation as
            // non-escaping; emit NEW_STACK so the runtime pool-borrows and
            // skips GC registration. NEW_STACK shares NEW_OBJECT's operand shape.
            bytecode::OpCode op = node->getIsStackAllocated()
                ? bytecode::OpCode::NEW_STACK
                : bytecode::OpCode::NEW_OBJECT;
            ctx.emitter.emitWithLocation(op, operands, node);
        }
    }

    ClassCompiler::NewObject ClassCompiler::newObject(const ast::NewNode& node,
                                                      const runtimeTypes::klass::ClassDefinition& classDef,
                                                      const std::vector<std::string>& typeArguments)
    {
        const auto& genericParams = classDef.getGenericParameters();
        if (types::DiamondSpelling::isDiamond(node.getClassName()) && !genericParams.empty())
        {
            return newDiamond(node, classDef);
        }
        // Build generic type bindings map (e.g., {T -> Int}) for parameter validation.
        NewObject created{node.getClassName()};
        for (size_t i = 0; i < genericParams.size() && i < typeArguments.size(); ++i)
        {
            created.bindings[genericParams[i].name] = typeArguments[i];
        }
        created.constructor = selectConstructor(classDef, node.getArguments(), created.bindings, node.getLocation());
        return created;
    }

    ClassCompiler::NewObject ClassCompiler::newDiamond(const ast::NewNode& node,
                                                       const runtimeTypes::klass::ClassDefinition& classDef)
    {
        const DiamondTypeArguments typeArguments(ctx, classDef, node);
        const auto select = [&] {
            return overload::ConstructorSelector(ctx, *paramValidator).select(
                classDef, node.getArguments(), {}, node.getLocation(),
                [&typeArguments](const auto& constructor) { return typeArguments.with(&constructor); });
        };
        const auto choice = selectForTarget(ctx, select);
        const auto bindings = choice.constructor ? choice.bindings : typeArguments.with(nullptr);
        const std::string type = typeArguments.typeOf(bindings);
        ctx.resolvedTypes[&node] = type;
        return {type, choice.constructor, bindings};
    }

    value::Value ClassCompiler::compileNew(ast::NewNode* node)
    {
        const std::string& className = node->getClassName();

        // Parse and validate generic type arguments (e.g., "Box<Int>" -> ["Int"])
        const auto typeArguments = parseAndValidateGenericTypeArguments(className, node->getLocation());

        const std::string baseClassName = className.substr(0, className.find('<'));
        if (ctx.compileTimeValidator)
        {
            ctx.compileTimeValidator->validateConstructorExists(baseClassName, node->getArgumentCount(),
                                                                node->getLocation());
        }

        const auto classDef = ctx.env->findClass(baseClassName);
        if (classDef && classDef->isAbstract())
        {
            throw errors::AbstractClassException("Cannot instantiate abstract class '" + baseClassName + "'",
                                                 node->getLocation());
        }
        const NewObject created = classDef ? newObject(*node, *classDef, typeArguments) : NewObject{className};
        if (created.constructor)
        {
            // A lambda body compiles in the class it is written in
            // (FunctionCompiler_Lambda), so that is the caller.
            types::ConstructorAccess::require(*ctx.env, baseClassName, *created.constructor,
                                              ctx.currentClassNode ? ctx.currentClassNode->getClassName() : "",
                                              node->getLocation());
        }
        emitNewObjectBytecode(node, created);

        return std::monostate{};
    }
}

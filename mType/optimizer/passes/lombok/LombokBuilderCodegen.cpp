#include "LombokBuilderCodegen.hpp"
#include "LombokAstBuilders.hpp"
#include "LombokTypeText.hpp"

#include "../../../ast/GenericType.hpp"
#include "../../../ast/GenericTypeParameter.hpp"
#include "../../../ast/AccessModifier.hpp"
#include "../../../ast/nodes/classes/ClassNode.hpp"
#include "../../../ast/nodes/classes/FieldNode.hpp"
#include "../../../ast/nodes/classes/MethodNode.hpp"
#include "../../../ast/nodes/classes/NewNode.hpp"

#include <string>
#include <utility>

namespace optimizer::passes::lombok
{
    using namespace ast;
    using namespace ast::nodes::classes;
    using namespace detail;
    using value::ValueType;

    namespace
    {
        using GenericParam = std::pair<std::string, std::shared_ptr<GenericType>>;

        std::unique_ptr<MethodNode> makeMethod(
            const std::string& name,
            std::shared_ptr<GenericType> retType,
            const std::vector<GenericParam>& params,
            std::shared_ptr<ASTNode> body,
            bool isStatic,
            const SourceLocation& at,
            const std::vector<GenericTypeParameter>& typeParameters = {})
        {
            // Not marked synthetic — see LombokCodegen.cpp: synthetic methods
            // land in a separate map the method-existence validator ignores.
            auto method = std::make_unique<MethodNode>(
                name, std::move(retType), params, std::move(body),
                isStatic,
                typeParameters,
                AccessModifier::PUBLIC, /*async*/ false, at);
            method->setGenerated(true);
            return method;
        }

        std::unique_ptr<ASTNode> makeNew(const std::string& className,
                                         std::vector<std::unique_ptr<ASTNode>> args,
                                         const SourceLocation& at)
        {
            return std::make_unique<NewNode>(className, std::move(args), at);
        }

        // `name<T, U>` for the type parameters `parameters`, or `name`.
        std::string typeWith(const std::string& name, const std::vector<GenericTypeParameter>& parameters)
        {
            std::string out = name;
            for (size_t i = 0; i < parameters.size(); ++i)
            {
                out += (i == 0 ? "<" : ",") + parameters[i].name;
            }
            return parameters.empty() ? out : out + ">";
        }

        bool isTaken(const std::string& name, const std::vector<GenericTypeParameter>& parameters)
        {
            for (const auto& parameter : parameters)
            {
                if (parameter.name == name) return true;
                for (const auto& bound : parameter.constraints)
                {
                    if (mentions(bound, name)) return true;
                }
            }
            return false;
        }

        // The owner's type parameters under other names (T as T1), also inside
        // their bounds: a static method may not reuse the name of a type
        // parameter of its class.
        std::vector<GenericTypeParameter> renamedParameters(const ClassNode* owner)
        {
            std::vector<GenericTypeParameter> taken = owner->getGenericParameters();
            std::vector<GenericTypeParameter> renamed;
            Bindings names;
            for (const auto& parameter : owner->getGenericParameters())
            {
                size_t number = 1;
                while (isTaken(parameter.name + std::to_string(number), taken)) ++number;
                renamed.emplace_back(parameter.name + std::to_string(number), parameter.constraints, parameter.location);
                taken.push_back(renamed.back());
                names[parameter.name] = renamed.back().name;
            }
            for (auto& parameter : renamed)
            {
                for (auto& bound : parameter.constraints) bound = substituteText(bound, names);
            }
            return renamed;
        }

        // The builder's part for the target's `field`. Its own field is mutable
        // and default-initialized (uninitialized fields are legal in mType and
        // read as null/zero until set fluently). The setter:
        // `<Builder> <field>(<T> <field>) { this.<field> = <field>; return this; }`
        void addField(ClassNode& builder, const FieldNode& field, const std::string& builderType,
                      const SourceLocation& at)
        {
            const std::string& name = field.getName();
            builder.addField(std::make_unique<FieldNode>(
                name, cloneFieldType(&field), /*initValue*/ nullptr,
                /*isStatic*/ false, /*isFinal*/ false, AccessModifier::PRIVATE, at));

            std::vector<std::unique_ptr<ASTNode>> stmts;
            stmts.push_back(makeThisFieldAssign(name, makeVar(name, at), at));
            stmts.push_back(makeReturn(makeThis(at), at));

            std::vector<GenericParam> params;
            params.emplace_back(name, cloneFieldType(&field));
            builder.addMethod(makeMethod(name, typeFromText(builderType), params, makeBlock(std::move(stmts), at),
                                         /*isStatic*/ false, at));
        }
    }

    std::unique_ptr<ClassNode> LombokBuilderCodegen::buildBuilderClass(
        const ClassNode* owner,
        const std::vector<const FieldNode*>& allFields,
        const shared::GeneratedCodePlace& place,
        const SourceLocation& at)
    {
        const std::string builderName = builderClassName(owner->getClassName());
        const auto& typeParameters = owner->getGenericParameters();
        auto builder = std::make_unique<ClassNode>(builderName, at);
        builder->setGenericParameters(typeParameters);
        const std::string builderType = typeWith(builderName, typeParameters);
        const std::string ownerType = typeWith(owner->getClassName(), typeParameters);

        for (const auto* f : allFields) addField(*builder, *f, builderType, place.of(*f, "Builder"));

        // `<Owner> build() { return new <Owner>(f0, f1, ...); }`
        {
            std::vector<std::unique_ptr<ASTNode>> ctorArgs;
            for (const auto* f : allFields)
                ctorArgs.push_back(makeThisField(f->getName(), at));

            std::vector<std::unique_ptr<ASTNode>> stmts;
            stmts.push_back(makeReturn(makeNew(ownerType, std::move(ctorArgs), at), at));

            std::vector<GenericParam> params;
            builder->addMethod(makeMethod(
                "build",
                typeFromText(ownerType),
                params,
                makeBlock(std::move(stmts), at),
                /*isStatic*/ false,
                at));
        }

        return builder;
    }

    std::unique_ptr<MethodNode> LombokBuilderCodegen::buildBuilderFactory(
        const ClassNode* owner,
        const SourceLocation& at)
    {
        const auto typeParameters = renamedParameters(owner);
        const std::string builderType = typeWith(builderClassName(owner->getClassName()), typeParameters);

        std::vector<std::unique_ptr<ASTNode>> noArgs;
        std::vector<std::unique_ptr<ASTNode>> stmts;
        stmts.push_back(makeReturn(makeNew(builderType, std::move(noArgs), at), at));

        std::vector<GenericParam> params;
        return makeMethod(
            "builder",
            typeFromText(builderType),
            params,
            makeBlock(std::move(stmts), at),
            /*isStatic*/ true,
            at,
            typeParameters);
    }
}

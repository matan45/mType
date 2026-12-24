#include "ProxyCodegen.hpp"
#include "ProxyAstBuilders.hpp"
#include "../../../ast/GenericTypeParameter.hpp"
#include "../../../ast/nodes/classes/ClassNode.hpp"
#include "../../../ast/nodes/classes/ConstructorNode.hpp"
#include "../../../ast/nodes/classes/FieldNode.hpp"
#include "../../../ast/nodes/classes/InterfaceNode.hpp"
#include "../../../ast/nodes/classes/MethodNode.hpp"
#include "../../../ast/nodes/functions/FunctionNode.hpp"
#include "../../../constants/StdlibContract.hpp"
#include "../../../value/ParameterType.hpp"

#include <utility>

namespace optimizer::passes::proxy
{
    using namespace ast;
    using namespace ast::nodes::classes;
    using ast::nodes::functions::FunctionNode;
    using namespace detail;
    namespace reflect = constants::stdlib::reflect;

    namespace
    {
        constexpr const char* HANDLER_FIELD = "h";
        constexpr const char* METHODS_FIELD = "methods";

        bool returnsVoid(const std::shared_ptr<GenericType>& type)
        {
            return !type || (!type->isGenericParameter() && type->getConcreteType() == value::ValueType::VOID);
        }

        // `this.h.invoke(this, this.methods[index], [p0, p1, ...])`
        std::unique_ptr<ASTNode> handlerCall(const FunctionNode& function, size_t index)
        {
            const auto& loc = function.getLocation();
            Nodes arguments;
            for (const auto& parameter : function.getGenericParameters())
            {
                arguments.push_back(makeVar(parameter.first, loc));
            }
            Nodes callArgs;
            callArgs.push_back(makeThis(loc));
            callArgs.push_back(makeIndex(makeThisField(METHODS_FIELD, loc), makeInt(static_cast<int64_t>(index), loc), loc));
            callArgs.push_back(makeArray(std::move(arguments), loc));
            return makeCall(makeThisField(HANDLER_FIELD, loc), reflect::INVOCATION_HANDLER_INVOKE, std::move(callArgs),
                            loc);
        }

        // The forwarding method's one statement: the call itself for a void
        // method, the result cast to the return type otherwise; null is let
        // through only for a nullable return type.
        std::unique_ptr<ASTNode> forwardingStatement(const FunctionNode& function, size_t index,
                                                     const std::string& interfaceName)
        {
            auto call = handlerCall(function, index);
            const auto returnType = function.getGenericReturnType();
            if (returnsVoid(returnType)) return call;

            const auto& loc = function.getLocation();
            auto castType = cloneType(*returnType);
            castType->setNullable(false);  // the parser refuses `(T?) x`
            if (returnType->isNullable())
            {
                return makeReturn(makeCast(std::move(call), std::move(castType), loc), loc);
            }
            Nodes checkArgs;
            checkArgs.push_back(std::move(call));
            checkArgs.push_back(makeStringLit(interfaceName + "." + function.getName(), loc));
            auto checked = makeStaticCall(reflect::PROXY, reflect::PROXY_CHECK_RETURN, std::move(checkArgs), loc);
            return makeReturn(makeCast(std::move(checked), std::move(castType), loc), loc);
        }
    }

    std::string ProxyCodegen::proxyClassName(const std::string& interfaceName)
    {
        return std::string(reflect::PROXY_CLASS_PREFIX) + interfaceName;
    }

    std::unique_ptr<ClassNode> ProxyCodegen::buildProxyClass(const InterfaceNode& iface,
                                                             const std::vector<ProxyMethod>& methods)
    {
        const auto& at = iface.getLocation();
        auto proxy = std::make_unique<ClassNode>(proxyClassName(iface.getName()), std::vector<GenericTypeParameter>{},
                                                 std::vector<std::string>{ iface.getName() }, at);
        proxy->addField(std::make_unique<FieldNode>(HANDLER_FIELD, std::make_shared<GenericType>(reflect::INVOCATION_HANDLER),
                                                    nullptr, /*isStatic*/ false, /*isFinal*/ true, AccessModifier::PRIVATE, at));
        proxy->addField(std::make_unique<FieldNode>(METHODS_FIELD, arrayOf(reflect::METHOD), nullptr,
                                                    /*isStatic*/ false, /*isFinal*/ true, AccessModifier::PRIVATE, at));
        proxy->addConstructor(buildConstructor(methods, at));
        for (size_t i = 0; i < methods.size(); ++i)
        {
            proxy->addMethod(buildForwarder(methods[i], i, iface.getName()));
        }
        return proxy;
    }

    // `public constructor(InvocationHandler h) { this.h = h; this.methods = Proxy::_methodsOf(...); }`
    std::unique_ptr<ASTNode> ProxyCodegen::buildConstructor(const std::vector<ProxyMethod>& methods, const SourceLocation& at)
    {
        Nodes owners;
        Nodes names;
        Nodes arities;
        for (const auto& method : methods)
        {
            owners.push_back(makeStringLit(method.owner, at));
            names.push_back(makeStringLit(method.function->getName(), at));
            arities.push_back(makeInt(static_cast<int64_t>(method.function->getParameterCount()), at));
        }
        Nodes lookupArgs;
        lookupArgs.push_back(makeArray(std::move(owners), at));
        lookupArgs.push_back(makeArray(std::move(names), at));
        lookupArgs.push_back(makeArray(std::move(arities), at));

        Nodes stmts;
        stmts.push_back(makeThisFieldAssign(HANDLER_FIELD, makeVar(HANDLER_FIELD, at), at));
        stmts.push_back(makeThisFieldAssign(
            METHODS_FIELD, makeStaticCall(reflect::PROXY, reflect::PROXY_METHODS_OF, std::move(lookupArgs), at), at));

        std::vector<std::pair<std::string, value::ParameterType>> params;
        params.emplace_back(HANDLER_FIELD, value::ParameterType::forClass(reflect::INVOCATION_HANDLER));
        return std::make_unique<ConstructorNode>(std::move(params), makeBlock(std::move(stmts), at), AccessModifier::PUBLIC,
                                                 at);
    }

    std::unique_ptr<ASTNode> ProxyCodegen::buildForwarder(const ProxyMethod& method, size_t index,
                                                          const std::string& interfaceName)
    {
        const FunctionNode& function = *method.function;
        std::vector<std::pair<std::string, std::shared_ptr<GenericType>>> params;
        for (const auto& [name, type] : function.getGenericParameters())
        {
            params.emplace_back(name, type ? cloneType(*type) : std::make_shared<GenericType>(value::ValueType::OBJECT));
        }
        const auto declared = function.getGenericReturnType();
        auto returnType = declared ? cloneType(*declared) : std::make_shared<GenericType>(value::ValueType::VOID);

        Nodes stmts;
        stmts.push_back(forwardingStatement(function, index, interfaceName));
        return std::make_unique<MethodNode>(function.getName(), std::move(returnType), params,
                                            makeBlock(std::move(stmts), function.getLocation()),
                                            /*isStatic*/ false, std::vector<GenericTypeParameter>{},
                                            AccessModifier::PUBLIC, /*async*/ false, function.getLocation());
    }
}

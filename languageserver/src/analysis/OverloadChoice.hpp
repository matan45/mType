#pragma once

#include "MemberHits.hpp"
#include "../../../mType/value/ParameterType.hpp"
#include "../../../mType/vm/compiler/overload/OverloadResolver.hpp"

#include <memory>
#include <optional>
#include <string>
#include <vector>

namespace ast { class ASTNode; }
namespace environment { class Environment; }
namespace runtimeTypes::global { class FunctionDefinition; }
namespace mtype::lsp { class ReceiverTypeResolver; }

namespace mtype::lsp::analysis
{
    // MYT-744 — the overload a call runs, ranked by the compiler's own
    // OverloadResolver. Code being typed is often incomplete: when the type of
    // an argument is unknown, or no single overload fits, the first one with as
    // many parameters answers.
    class OverloadChoice
    {
    public:
        struct Call
        {
            const std::vector<std::unique_ptr<ast::ASTNode>>& arguments;
            std::vector<std::string> typeArguments;
            std::string callerClass;  // the class it is written in; "" outside of one
        };

        // `resolver` types the arguments; both are borrowed.
        OverloadChoice(const environment::Environment& env, const ReceiverTypeResolver& resolver);

        // One of `hits`, the methods of one name, most-derived first; nullptr
        // when none has as many parameters.
        const MethodHit* method(const std::vector<MethodHit>& hits, const Call& call) const;

        // The free function `name`; nullptr when none has as many parameters.
        std::shared_ptr<runtimeTypes::global::FunctionDefinition> function(const std::string& name,
                                                                           const Call& call) const;

        // The type of any expression as an operand or argument.
        std::optional<value::ParameterType> argumentType(const ast::ASTNode* argument) const;

    private:
        // How the parameter types of `hits` read where the call is.
        vm::compiler::overload::OverloadResolver::CallSite callSiteOf(const std::vector<const MethodHit*>& hits,
                                                                      const std::string& callerClass) const;
        // nullopt when the type of one of them is unknown.
        std::optional<std::vector<value::ParameterType>> argumentTypes(const Call& call) const;

        const environment::Environment& env_;
        const ReceiverTypeResolver& resolver_;
    };
}

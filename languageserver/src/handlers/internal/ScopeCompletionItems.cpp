#include "ScopeCompletionItems.hpp"

#include "../../analysis/CompletionScope.hpp"
#include "../../analysis/TypeNames.hpp"

namespace mtype::lsp::internal
{
    namespace
    {
        std::string bindingDetail(const analysis::ScopeBinding& binding)
        {
            std::string type = analysis::typeNameOf(binding.type);
            if (type.empty()) {
                const bool parameter = binding.kind == analysis::BindingKind::Parameter
                    || binding.kind == analysis::BindingKind::LambdaParameter;
                return parameter ? "parameter" : "variable";
            }
            if (binding.nullable && type.back() != '?') type += '?';
            return type;
        }
    }

    std::vector<CompletionItem> scopeBindingItems(const analysis::CompletionScope& scope)
    {
        std::vector<CompletionItem> items;
        for (const auto* binding : scope.visible()) {
            CompletionItem item;
            item.label = binding->name;
            item.kind = static_cast<int>(CompletionItemKind::Variable);
            item.detail = bindingDetail(*binding);
            item.insertText = binding->name;
            item.filterText = binding->name;
            items.push_back(std::move(item));
        }
        return items;
    }
}

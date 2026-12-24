#include "OverrideAnnotationChecker.hpp"

#include <string>

#include "../diagnostics/DiagnosticBuilder.hpp"
#include "../diagnostics/ErrorCodeRegistry.hpp"
#include "../diagnostics/SourceFileCache.hpp"
#include "../environment/registry/ClassDefinition.hpp"
#include "../environment/registry/MethodDefinition.hpp"
#include "../environment/registry/OverrideSignature.hpp"
#include "../ast/AccessModifier.hpp"

namespace analysis
{
    namespace
    {
        // Best-effort indent extraction. Reads the source line that
        // contains the method declaration from the SourceFileCache and
        // returns its leading whitespace prefix. Returns an empty string
        // if the file or line is not cached — the inserted annotation
        // will then sit at column 0, which is uglier but still correct.
        std::string indentPrefixOf(const errors::SourceLocation& loc)
        {
            auto line = diagnostics::SourceFileCache::instance().getLine(
                loc.getFilename(), loc.getLine());
            if (!line) return "";
            std::string prefix;
            for (char c : *line)
            {
                if (c == ' ' || c == '\t')
                {
                    prefix.push_back(c);
                }
                else
                {
                    break;
                }
            }
            return prefix;
        }

        diagnostics::Diagnostic buildMissingOverrideDiagnostic(
            const runtimeTypes::klass::MethodDefinition& child,
            const runtimeTypes::klass::MethodDefinition& parent)
        {
            const std::string indent = indentPrefixOf(child.getSourceLocation());

            // Insert "@Override\n<indent>" immediately before the child
            // method declaration. Zero-width edit at the method's start.
            diagnostics::Suggestion fix;
            fix.label = "add '@Override'";
            fix.renderedHint = "help: add '@Override' before the method";
            fix.edits.push_back(diagnostics::TextEdit{
                child.getSourceLocation(),
                child.getSourceLocation(),
                "@Override\n" + indent
            });
            fix.applicability = diagnostics::FixApplicability::MachineApplicable;

            return diagnostics::DiagnosticBuilder(diagnostics::codes::MissingOverride)
                .withMessage("method '" + child.getName()
                              + "' overrides parent method without '@Override' annotation")
                .withPrimary(child.getSourceLocation(), "missing '@Override'")
                .withSecondary(parent.getSourceLocation(), "parent method declared here")
                .withSuggestion(std::move(fix))
                .withSourceException("MissingOverrideWarning")
                .build();
        }
    } // namespace

    std::vector<diagnostics::Diagnostic> OverrideAnnotationChecker::check(
        const runtimeTypes::klass::ClassDefinition& cls)
    {
        std::vector<diagnostics::Diagnostic> out;

        // Skip the check entirely if there's no parent — nothing to override.
        if (!cls.getParentClass())
        {
            return out;
        }

        for (const auto& [methodName, overloads] : cls.getInstanceMethods())
        {
            for (const auto& method : overloads)
            {
                if (!method) continue;
                if (method->hasAnnotation("Override")) continue;
                if (method->isGenerated()) continue;

                // A private method is not visible to subclasses, so the child
                // isn't really overriding it.
                const auto inherited = runtimeTypes::klass::OverrideSignature::findOverridden(*method, cls);
                if (!inherited || inherited->getAccessModifier() == ast::AccessModifier::PRIVATE)
                {
                    continue;
                }

                out.push_back(buildMissingOverrideDiagnostic(*method, *inherited));
            }
        }

        return out;
    }
}

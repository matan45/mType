#include "WorkspaceFileParser.hpp"

#include "../DocumentManager.hpp"  // full definition of SymbolLocationInfo
#include "../utils/MemoryFileReader.hpp"
#include "BestEffortLexer.hpp"
#include "SymbolRegistrationVisitor.hpp"
#include "TypeGraphExtractor.hpp"

#include "../../../mType/lexer/Lexer.hpp"
#include "../../../mType/parser/Parser.hpp"
#include "../../../mType/services/ImportManager.hpp"
#include "../../../mType/environment/EnvironmentBuilder.hpp"
#include "../../../mType/ast/nodes/classes/ClassNode.hpp"
#include "../../../mType/ast/nodes/classes/InterfaceNode.hpp"
#include "../../../mType/ast/nodes/functions/FunctionNode.hpp"
#include "../../../mType/ast/nodes/statements/ProgramNode.hpp"
#include "../../../mType/optimizer/passes/LombokSynthesisPass.hpp"
#include "../../../mType/optimizer/base/OptimizationContext.hpp"
#include "../../../mType/optimizer/OptimizationConfig.hpp"
#include "../../../mType/token/TokenType.hpp"

#include <iostream>
#include <memory>
#include <unordered_map>
#include <utility>

namespace mtype::lsp::analysis
{
    namespace
    {
        // SymbolRegistrationVisitor builds qualified names like "Foo.method"
        // for class members. The symbol tables only keep top-level names;
        // filter the rest.
        bool isTopLevelKey(const std::string& key)
        {
            return key.find('.') == std::string::npos;
        }

        // What each top-level name of the program is, by its first
        // declaration: the visitor doesn't return kinds.
        std::unordered_map<std::string, WorkspaceSymbolKind> topLevelKinds(ast::ASTNode* program)
        {
            std::unordered_map<std::string, WorkspaceSymbolKind> kinds;
            auto* prog = dynamic_cast<ast::ProgramNode*>(program);
            if (!prog) return kinds;
            for (const auto& stmt : prog->getStatements())
            {
                if (auto* cls = dynamic_cast<ast::ClassNode*>(stmt.get()))
                {
                    kinds.emplace(cls->getClassName(), WorkspaceSymbolKind::Class);
                }
                else if (auto* iface = dynamic_cast<ast::InterfaceNode*>(stmt.get()))
                {
                    kinds.emplace(iface->getName(), WorkspaceSymbolKind::Interface);
                }
                else if (auto* fn = dynamic_cast<ast::FunctionNode*>(stmt.get()))
                {
                    kinds.emplace(fn->getName(), WorkspaceSymbolKind::Function);
                }
            }
            return kinds;
        }

        // Throws on any syntax error: the parser has no error recovery.
        std::unique_ptr<ast::ASTNode> parseProgram(const std::string& fileUri,
                                                   const std::string& content)
        {
            auto memReader = std::make_unique<MemoryFileReader>();
            memReader->setContent(fileUri, content);

            lexer::Lexer lex(fileUri, std::move(memReader));
            auto importMgr = std::make_unique<services::ImportManager>();
            // The analysis resolves import aliases itself and needs the written names.
            parser::Parser parser(lex, std::move(importMgr), parser::ImportAliasMode::AsWritten);
            return parser.parseProgram();
        }

        std::vector<WorkspaceSymbol> collectSymbols(ast::ASTNode* program,
                                                    const std::string& fileUri)
        {
            auto env = environment::EnvironmentBuilder::createDefault();
            SymbolRegistrationVisitor visitor(env);
            visitor.processProgram(program, fileUri);

            const auto kinds = topLevelKinds(program);
            std::vector<WorkspaceSymbol> symbols;
            for (const auto& [key, info] : visitor.getSymbolLocations())
            {
                if (!isTopLevelKey(key)) continue;

                WorkspaceSymbol sym;
                sym.name = key;
                sym.fileUri = fileUri;
                sym.line = info.line;
                sym.column = info.column;
                const auto kind = kinds.find(key);
                sym.kind = kind == kinds.end() ? WorkspaceSymbolKind::Unknown : kind->second;
                symbols.push_back(std::move(sym));
            }
            return symbols;
        }

        // DocumentManager runs this one optimizer pass so the members it
        // generates (@Getter/@Setter accessors, toString, ...) are visible.
        // Mirror it so a closed file exposes what an open one does
        // (DocumentManager::parseDocument).
        std::unique_ptr<ast::ASTNode> applyLombok(std::unique_ptr<ast::ASTNode> program)
        {
            auto env = environment::EnvironmentBuilder::createDefault();
            optimizer::OptimizationConfig config;
            config.setPositionGeneratedCode(false);
            optimizer::base::OptimizationContext context(env, config);
            optimizer::passes::LombokSynthesisPass pass;
            return pass.optimize(std::move(program), context);
        }

        // The pass consumes the AST, so after a throw the file is parsed
        // again and indexed without generated members.
        std::unique_ptr<ast::ASTNode> withLombok(std::unique_ptr<ast::ASTNode> program,
                                                 const std::string& fileUri,
                                                 const std::string& content)
        {
            try
            {
                return applyLombok(std::move(program));
            }
            catch (const std::exception& e)
            {
                std::cerr << "[mType LSP] Lombok synthesis failed for "
                          << fileUri << ": " << e.what() << std::endl;
            }
            catch (...)
            {
                std::cerr << "[mType LSP] Lombok synthesis failed for "
                          << fileUri << ": unknown exception" << std::endl;
            }
            return parseProgram(fileUri, content);
        }
    } // namespace

    std::optional<ParsedWorkspaceFile> WorkspaceFileParser::parse(const std::string& fileUri,
                                                                  const std::string& content)
    {
        if (fileUri.empty()) return std::nullopt;

        try
        {
            auto program = parseProgram(fileUri, content);
            if (!program) return std::nullopt;

            ParsedWorkspaceFile parsed;
            parsed.symbols = collectSymbols(program.get(), fileUri); // raw AST, before Lombok
            program = withLombok(std::move(program), fileUri, content);
            // The parser keeps only a short lookahead, so ranges need the
            // token list lexed again, as DocumentManager does. On a lexer
            // error the tokens read so far are kept and ranges degrade to the
            // fallbacks; only their type, length and location are used.
            const auto tokens = lexBestEffort(fileUri, content).tokens;
            parsed.types = TypeGraphExtractor::extract(program.get(), content, tokens, fileUri);
            return parsed;
        }
        catch (const std::exception& e)
        {
            // Log so indexing failures are diagnosable. Don't propagate: one
            // bad file shouldn't bring down the whole index, and the user sees
            // proper diagnostics for the file when they open it.
            std::cerr << "[mType LSP] Workspace index parse failed for "
                      << fileUri << ": " << e.what() << std::endl;
        }
        catch (...)
        {
            std::cerr << "[mType LSP] Workspace index parse failed for "
                      << fileUri << ": unknown exception" << std::endl;
        }
        return std::nullopt;
    }
}

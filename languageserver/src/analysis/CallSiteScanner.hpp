#pragma once

#include "../../../mType/token/Token.hpp"

#include <optional>
#include <string>
#include <vector>

namespace mtype::lsp::analysis
{
    // MYT-430 — what kind of callee an argument list belongs to.
    enum class CalleeKind
    {
        Function,          // foo(          (also an unqualified method of the enclosing class)
        Method,            // recv.m(  recv?.m(  a.b().m(  arr[0].m(  super.m(  this.m(
        StaticMethod,      // Cls::m(
        Constructor,       // new Cls(  new Cls<T>(
        SuperConstructor,  // super(  and the  : super(  constructor initializer
        ThisConstructor,   // this(
    };

    // The innermost call whose argument list holds the caret.
    struct CallSite
    {
        CalleeKind kind = CalleeKind::Function;
        // The called name: the function / method name, or the class of `new`.
        // Empty for SuperConstructor / ThisConstructor.
        std::string name;
        // Method: the receiver expression's source text ("p", "a.b()",
        // "arr[0]", "super", "this"). StaticMethod: the class name.
        std::string receiverText;
        // Top-level commas typed so far in that argument list: the index of
        // the argument being typed.
        int activeParameter = 0;
        // Something is already typed in that argument (`f(5|`, `f(a, b|`):
        // then a call with no parameters no longer fits.
        bool argumentTyped = false;
    };

    // Finds the call around a caret at 0-based (line, character) of `content`.
    // Only the text before the caret is read, lexed with the real mType lexer
    // (under a scratch name, so no document's diagnostic source is touched),
    // so a call may span lines. A lexer error on an earlier line (a stray or
    // mismatched bracket) doesn't hide the rest: lexing restarts on the line
    // after it. Commas are counted per argument list: nested
    // calls, lambdas, array literals, interpolated strings and type arguments
    // (`new Map<K, V>(`, `f<A, B>(`) keep their commas to themselves, and a
    // string literal is one token. nullopt when the caret isn't inside a
    // call's parentheses (a declaration's parameter list, `if (`, a grouping
    // paren, or a block `{` between the caret and the call).
    std::optional<CallSite> findCallSite(const std::string& content, int line, int character);

    // The same scan over tokens already lexed from `text` (no END token
    // needed), every one of them before the caret. Exposed for tests.
    std::optional<CallSite> findCallSiteInTokens(const std::vector<token::Token>& tokens, const std::string& text);
}

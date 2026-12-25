---
title: Language Server
sidebar_position: 5
---

# Language Server

`mtype-language-server` is a standalone LSP server that reuses the core compiler's parser, project, and import infrastructure.

## Capabilities

- Completion (members, symbols, paths; in a class also the members that need no `this.`)
- Go-to-definition
- Hover
- Find references
- Code actions
- Code lens
- Signature help
- Formatting
- Diagnostics
- Semantic tokens
- Call hierarchy (prepare, incoming calls, outgoing calls) — direct syntactic calls for top-level functions, methods, and constructors; hybrid resolution (class-pinned for `Class::m()`, `new C()`, `super.m()`, `this.m()`; name-only otherwise); lambdas are transparent (calls inside attribute to the enclosing real callable); scans documents loaded in the editor

Diagnostics are the compiler's errors, with its texts, for the whole file at once: syntax, unknown names and types, bounds of type arguments, variables read before they are assigned, unknown fields, abstract methods left out, operands an [operator](../language/primitives.md#operators) does not take, and `case` labels that can never match. The server reports an operand only when its type is certain. For the result of a function, a static method or an overloaded method, and for a nullable value that is checked somewhere in the same function, the compiler has the last word.

The server finds the reflection library for [`getClass()` without an import](../stdlib/reflect.md#getclass-without-an-import) as the compiler does (for `MTYPE_LIB` and the `lib` folder, in its own environment and beside its own executable), and reports the same errors. When a library folder is found above the file, a quick fix adds the import. Search paths outside the workspace are not read, so the missing-library error is not shown for a project that has one.

## Using Call Hierarchy

Place the cursor on a function, method, or constructor name (declaration or call site) and invoke any of:

- Right-click → **Show Call Hierarchy**
- Keyboard: **Shift+Alt+H** (VS Code default)
- Command Palette → **Calls: Show Call Hierarchy**

A panel opens with two toggles at the top: **↑ Callers** (incoming) and **↓ Callees** (outgoing). Each row drills in recursively; clicking a row jumps to that call site. Cursor on a non-callable (variable, type annotation, keyword) is a silent no-op.

## Protocol

The server reads and writes LSP messages on stdin and stdout; stderr carries free-form logs.

- **Every request gets one reply.** Malformed params answer `-32602` (InvalidParams), a failure inside the server `-32603` (InternalError), an unknown method `-32601`. Both failures are also sent as `window/logMessage`, so they show in the editor's language-server log. A notification that fails is logged.
- **Bad input doesn't end the session.** A message that isn't valid JSON, or a frame without a usable `Content-Length`, answers `-32700` with a `null` id, and the server goes on with the next message. Something that isn't a request object answers `-32600`.
- **Lifecycle.** Requests before `initialize` answer `-32002`, and after `shutdown` `-32600`. The process exit code is 0 after `shutdown`, otherwise 1.
- **Commands.** Code lenses carry the command `mtype.showReferences` with the document URI, the position and the locations. It is a client-side command: the editor shows the locations itself (the VS Code extension registers it). The server has no commands of its own, so it doesn't advertise `executeCommandProvider`.

## Build

The language server is built as part of the main solution build:

```bash
runPremake.bat                      # Windows
# or: premake5 gmake2 && make       # Linux / macOS
```

Output: `bin/mtype-language-server/Release/x64/mtype-language-server[.exe]`.

## Wiring Up an Editor

The server speaks LSP over stdio. Point your editor at the binary path; concrete examples for Neovim, Helix, Emacs, Zed, and Sublime are in the [extension README](https://github.com/matan45/mType/blob/dev/mtype-vscode-extension/README.md).

## See Also

- [VS Code Extension](vscode-extension.md)
- [`languageserver/README.md`](https://github.com/matan45/mType/blob/dev/languageserver/README.md) — build details and protocol notes.

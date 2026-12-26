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
- Find references and rename, in the whole workspace
- Code actions
- Code lens
- Signature help
- Formatting
- Diagnostics
- Semantic tokens
- Call hierarchy (prepare, incoming calls, outgoing calls)

Diagnostics are the compiler's errors, with its texts, for the whole file at once: syntax, unknown names and types, bounds of type arguments, variables read before they are assigned, unknown fields, abstract methods left out, operands an [operator](../language/primitives.md#operators) does not take, conditions that are no bool, `a[i]` of something that is no array, `case` labels that can never match, constructors that may not be called there or call each other in a circle, and generic calls whose type arguments nothing says. The server reports an operand, an argument or a condition only when its type is certain. For the result of a function, a static method or an overloaded method, and for a nullable value that is checked somewhere in the same function, the compiler has the last word.

The server finds the reflection library for [`getClass()` without an import](../stdlib/reflect.md#getclass-without-an-import) as the compiler does (for `MTYPE_LIB` and the `lib` folder, in its own environment and beside its own executable), and reports the same errors. When a library folder is found above the file, a quick fix adds the import. Search paths outside the workspace are not read, so the missing-library error is not shown for a project that has one.

## Searches in the Workspace

Find references, rename and the callers of the call hierarchy look at every `.mt` file below the opened folder, except in hidden folders and in `bin`, `obj`, `build` and `node_modules`. A file need not be open. When it is, the text in the editor counts, not the one on disk. The answer does not depend on what you opened or searched before, and it is complete also while the server still indexes the workspace after its start.

- **A call belongs to the class of its receiver.** `list.add(1)` is a reference to `ArrayList.add`, and to the method of a parent or an interface that it overrides or implements, when `list` is an `ArrayList`. Where the server does not know the type of the receiver, the call counts for every class that has a method of that name.
- **Type names** count in declarations, type annotations, `extends`, `implements`, type arguments, `new` and `Class::member`, but not in comments and texts.
- **Local variables, parameters and fields** are searched for by name in their own file.
- **Rename** changes all of these files that use the name, or refuses with a message. It refuses names of the standard library, and names that it cannot tell apart, such as a method that two unrelated classes declare.

## Projects

A file belongs to the `.mtproj` in its own folder or in the nearest folder above it, as for the compiler. So one opened folder may hold several projects, each with its own search paths, aliases and `mt_modules/`, and may itself lie inside of a project. A file below no `.mtproj` has no search paths and no aliases of its own. A changed `.mtproj` is read again at once when the editor reports the change (the VS Code extension does). One that cannot be read counts as a project without entries, and does not affect the others.

Search paths and aliases that lead outside the opened folder and the project's folder are not read. An import that may be found there is not reported as missing, and what depends on it is left to the compiler. To have it checked in the editor, open a folder that holds both.

## Using Call Hierarchy

Place the cursor on a function, method, or constructor name (declaration or call site) and invoke any of:

- Right-click → **Show Call Hierarchy**
- Keyboard: **Shift+Alt+H** (VS Code default)
- Command Palette → **Calls: Show Call Hierarchy**

A panel opens with two toggles at the top: **↑ Callers** (incoming) and **↓ Callees** (outgoing). Each row drills in recursively; clicking a row jumps to that call site. Cursor on a non-callable (variable, type annotation, keyword) is a silent no-op.

A call inside a lambda belongs to the function or method around it. A call in the initial value of a field belongs to the field, and one in top-level code to the file, which is shown by its name. Overloads share one entry. `super.get()` is a call of the inherited method, not of one that overrides it.

## Protocol

The server reads and writes LSP messages on stdin and stdout; stderr carries free-form logs.

- **Every request gets one reply.** Malformed params answer `-32602` (InvalidParams), a failure inside the server `-32603` (InternalError), an unknown method `-32601`. Both failures are also sent as `window/logMessage`, so they show in the editor's language-server log. A notification that fails is logged.
- **Bad input doesn't end the session.** A message that isn't valid JSON, or a frame without a usable `Content-Length`, answers `-32700` with a `null` id, and the server goes on with the next message. Something that isn't a request object answers `-32600`.
- **Order and cancellation.** Messages are handled one after the other, in the order they arrive. `$/cancelRequest` is seen at once, also while a request runs: a request that still waits is not run any more, and find references, rename and incoming calls stop at the next file. Both answer `-32800` (RequestCancelled). Other requests that already run are short and answer as usual.
- **Edits and imports.** The errors of the edited document are sent after each edit. Those of the other open documents that import it, directly or through other files, follow when no message has come for a quarter of a second.
- **Lifecycle.** Requests before `initialize` answer `-32002`, and after `shutdown` `-32600`. The server ends with `exit` or when its input ends, after it has answered what came before. `exit` cancels the requests that are not answered yet, and so does the end of the input after a second; they answer `-32800`. The process exit code is 0 after `shutdown`, otherwise 1.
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

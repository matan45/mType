#pragma once

namespace environment { class Environment; }

namespace mtype::lsp::analysis
{
    // Copying one Environment's definitions into another. Definitions are
    // shared, not cloned: both environments then hold the same
    // ClassDefinition / InterfaceDefinition / FunctionDefinition objects,
    // so neither may mutate them (the LSP only reads them).

    // Copies every class, interface and function of `from` into `to`. A class
    // or interface `to` already has is overwritten; a function is appended as
    // another overload, so merge into a fresh environment, or functions pile
    // up (MYT-426 — ImportResolver's import merge).
    void registerAll(const environment::Environment& from, environment::Environment& to);

    // MYT-428 — copies only the classes, interfaces and functions whose names
    // `to` doesn't have yet: `to`'s own definitions win, and no function gains
    // a duplicate overload (the natives every default environment registers
    // are skipped the same way).
    void registerMissing(const environment::Environment& from, environment::Environment& to);
}

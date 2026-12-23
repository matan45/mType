#pragma once

#include <string>

namespace vm::bytecode
{
    class BytecodeProgram;
}

// Compiles source against the classes of an already compiled library, the way
// ProjectBuilder compiles a project that depends on a .mtcLib.
namespace tests::testFramework
{
    // `source` compiled to bytecode, written out and read back.
    vm::bytecode::BytecodeProgram compiledLibrary(const std::string& source);

    // The error compiling `consumerPath` against `libraryProgram`'s classes
    // gives, or "" when it compiles.
    std::string compileAgainstStubs(const vm::bytecode::BytecodeProgram& libraryProgram,
                                    const std::string& consumerPath);
}

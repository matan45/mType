#pragma once

#include <cstdint>

namespace vm::bytecode
{
    // .mtc format version (MYT-545: the one constant the writer and the reader
    // share). The reader rejects any other version with a "recompile"
    // diagnostic, so a stale .mtc cannot silently misexecute against a newer
    // interpreter. A .mtcLib embeds a whole program stream, so it carries this
    // version too (MtcLibHeader::CURRENT_VERSION versions only the container).
    //
    // History:
    //   8: MYT-202 compile-time fused superinstructions
    //   9: MYT-B1 dead lambda opcodes removed (LAMBDA_INVOKE / CLOSURE /
    //      LOAD_UPVALUE / STORE_UPVALUE / CLOSE_UPVALUE) — opcode numbering
    //      shifted, so prior .mtc files reference the wrong numeric op for
    //      every entry past the deletions.
    //   10: MYT-290 serialized static-initializer function list.
    //   11: Serialized top-level local names for debugger variable inspection.
    //   12: MYT-375 typed annotation array payloads.
    //   13: MYT-375 annotation schema default value type.
    //   14: MYT-380 serialized per-function local-variable names for debugger inspection.
    //   15: MYT-606 INT_TO_FLOAT (the unused TYPE_CONVERT slot) is emitted at
    //       int-to-float stores and mixed comparisons; older .mtc files lack
    //       those conversions, so they must be recompiled.
    //   16: MYT-611 facts a loaded program used to lose: function
    //       parameter types, nullability, async flag and type parameters;
    //       field and return nullability; constructor access and trivial
    //       (copy-only) constructors; and a record for the implicit
    //       constructor of a class that declares none.
    //   17: MYT-596 / MYT-615 each method parameter's declared nullability.
    //   18: MYT-631 a value-class method that assigns a field of `this`.
    //   19: MYT-545 the reflective facts of source: method async, synthetic,
    //       type parameters with bounds and link name; constructor link name;
    //       class visibility and type-parameter bounds; interface annotations
    //       and type-parameter bounds (on the interface and its methods).
    //   20: MYT-651 an interface method's async flag, its own annotations and
    //       each parameter's annotations.
    //   21: Several changes share this version:
    //       - MYT-729 ARRAY_GET_ALIAS and the four RESERVED_ARRAY_* slots are
    //         gone, so every later opcode has another number; NEW_ARRAY and
    //         NEW_ARRAY_MULTI have no plain-storage operand.
    //       - MYT-721 NEW_OBJECT, NEW_STACK, NEW_VALUE_OBJECT,
    //         SUPER_CONSTRUCTOR and THIS_CONSTRUCTOR may name the constructor
    //         they run (a third operand, its type signature), when the class
    //         has several with that many parameters.
    //   22: MYT-743 a function's own name and overload name, where they are not
    //       its key (a stack trace of a loaded program named the bare entry);
    //       MYT-737 the fingerprint of each class's source;
    //       MYT-739 the program is a SealedBlock (its size and checksum first);
    //       MYT-744 the interfaces the program makes lambdas for, which LAMBDA
    //       names in the operand that was the count of an unused list.
    //   23: MYT-757 the libraries the program was compiled with, and the file
    //       that declares each interface;
    //       MYT-750 a call of an instance method is named after the class or
    //       interface that declares the method ("Bag::put/T"); it was the
    //       static type of the receiver, or no type for an interface;
    //       MYT-752 a type that names type parameters marks them ("Box<#T>",
    //       TYPE_PARAMETER_MARK), and a function keeps the bounds of its type
    //       parameters; CHECK_TYPE (it was in no program) is emitted where the
    //       `R` of a call is not known and goes into a primitive;
    //       MYT-749 ARRAY_GET may name the element type (its first operand),
    //       where an element that was never set must not be read.
    inline constexpr uint32_t BYTECODE_FORMAT_VERSION = 23;

    // The first four bytes of a program: "MTYP" (as a little-endian number).
    inline constexpr uint32_t BYTECODE_MAGIC = 0x4D545950;
}

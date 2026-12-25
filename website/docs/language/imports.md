---
title: Imports
sidebar_position: 7
---

# Imports

mType uses file-path-based imports rooted at the project's import search paths (configured in `.mtproj`).

## Wildcard

```mtype
import * from "lib/collections/ArrayList.mt";
```

Imports every public symbol from the target file.

## Selective

```mtype
import { Calculator, divide, subtract } from "selective_import_utils.mt";
```

Imports only the named symbols. A name the file does not declare is a compile error.

## Aliased

```mtype
import { Int as MyInt } from "lib/primitives/Int.mt";
```

Gives the imported class, interface or function another name in this file.

- The alias belongs to the file that imports it. Other files do not see it, and at run time the class keeps its own name: `getClass().getName()` answers `Int`, and `Class.forName("MyInt")` finds nothing.
- Write the import above the first use of the alias.
- One list can give a symbol several names: `import { Int, Int as MyInt, Int as Whole } from "lib/primitives/Int.mt";`. All of them mean the same class.
- A class, interface, annotation, function or type parameter of the file cannot take the alias's name.
- An alias avoids a clash with a name of your own, not a clash between two libraries: a program holds one class of a name, so importing `Vector2` from two libraries is an error, with or without aliases.

## Compiled libraries

```mtype
import lib "Cells";
```

Says that the file uses the classes and functions of a compiled library (`Cells.mtcLib`). The name must be that of a `<Package>` of the project above the file; any other name is a compile error. The import does not bring the library into the program: the project does, and with it every file can use its declarations. See [Packages](../cli/projects.md#packages) for where the library is looked for, in a build and in a run.

## Visibility — `public` and `private`

Top-level declarations control whether they can be imported from other files. The modifier goes on the **declaration**, not on the `import` statement — there is no `public import` or `private import` syntax in mType.

```mtype
// utils/MathCore.mt

public class MathCore {
    public function square(int x): int { return x * x; }
}

public function abs(int n): int {
    return n < 0 ? -n : n;
}

// File-local — can't be imported
private function internalHelper(int x): int {
    return x * 2;
}

public  int[] publicNumbers  = [1, 2, 3];
private int[] privateNumbers = [10, 20];
```

- **Default visibility is public.** A declaration without a modifier behaves the same as `public`.
- **`private` declarations are file-local.** Trying to import them from another file is a compile error.
- The modifier applies to: classes, interfaces, functions, annotations, and top-level variables / arrays / objects.

### Re-exports are NOT transitive

If file `B.mt` imports something from `A.mt`, that symbol does **not** automatically flow through to whoever imports `B.mt`. To expose a chain of types across module boundaries, use **inheritance** — a `public` subclass in `B.mt` extending a class from `A.mt` is visible to `B`'s importers without re-exporting `A`.

```mtype
// A.mt
public class Base {
    public function hello(): string { return "hi"; }
}

// B.mt
import { Base } from "./A.mt";
public class Mid extends Base { }   // importers of B see Mid (and its inherited hello)
```

The same rule applies to private symbols: even if `B.mt` imports a private symbol from `A.mt` directly, no third file can reach it through `B`.

### One name, one declaration

A program may declare a class or interface name only once, across all the files it imports. A second class, a class and an interface with one name, or two different interfaces with one name are a duplicate-declaration error. (An interface that repeats the first one exactly is accepted.) The same holds for two functions with one name and the same parameter types; with other parameter types they are [overloads](classes.md#overloading). A `private` declaration counts too: its name belongs to the program, although other files cannot import it. A class of the program and an interface of a linked `.mtcLib`, or the reverse, may not share a name either; the error names the library.

The rule includes linked libraries: the program and a `.mtcLib`, or two `.mtcLib`s used together, may not declare two different classes, or two different interfaces, with one name. The error names the library and both files, whether the library is linked by the project or loaded with `Library::load`. The same declaration in both is accepted, which is how a program and its libraries can each bring the same standard library class; unloading one library leaves the class to the others. It must have the same members, and come from a file of the same name.

When the declarations are the same but the code is not (a method's body, a field's initial value), the program or library was built with another version of the file. That is a warning of the build, `MT-W2003`, which names the classes and the library: a method then runs the version of the code that calls it, and a static field starts with the library's value. Build both with the same file to end it. White space, comments, line endings and a written-out default modifier (`private int x;` for `int x;` in a class) make no difference.

Functions may share a name with a library's. A call in the program runs the program's own function if one of its overloads accepts the arguments, and the library's otherwise. Code in the library keeps calling the library's functions.

## Resolution

- The path string is resolved against the project's import search paths (`<SearchPath>` in `.mtproj`).
- The default search root is the project's source directory; `lib/...` paths resolve against the bundled standard library.
- Imports always target a single `.mt` file. There are no package-style multi-file imports.
- An import stands at the top level of its file. Inside a function, a branch or a block it is an error: `import is only allowed at the top level of a file`.

- The one import the compiler adds itself is that of `lib/reflect`, for a program that calls `getClass()`: see [Reflection](../stdlib/reflect.md#getclass-without-an-import).

## Cycles

A file may not import itself, directly or through other files. The error is at the import that closes the circle:

```text
error[MT-E7001]: Circular import detected: ./a.mt
  --> b.mt:1:1
```

It is the same error whether the program is run, compiled with `--compile` or built with `--build`, and the language server reports it too. If the import that closes the circle is in another file, the editor marks the import that leads there and links to the closing one. To see every file of the circle, use `mType --deps --cycles` with a project. Move what the files share into a file of its own to break it.

Two files that import the same third file are not circular: each file is compiled once.

## Example: a Multi-file Project

```text
src/
  main.mt
  models/
    User.mt
    Post.mt
```

`main.mt`:

```mtype
import { User } from "models/User.mt";
import { Post } from "models/Post.mt";

function main(): void {
    User u = new User("Alice");
    Post p = new Post(u, "Hello");
    print(p.toString());
}

main();
```

To run multi-file projects, use the project system — see [CLI / Projects](../cli/projects.md).

## See Also

- [CLI / Projects](../cli/projects.md) — `.mtproj` configuration and the `--build` workflow.
- [Standard Library / Overview](../stdlib/overview.md) — what's available under `lib/`.

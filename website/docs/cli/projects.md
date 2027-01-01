---
title: Projects & Workspaces
sidebar_position: 2
---

# Projects and Workspaces

For anything beyond a single script, mType uses an XML project file (`.mtproj`) and an optional workspace file (`.mtworkspace`).

## `.mtproj`

A project file declares:

- `<Source>` with `<Include>` and `<Exclude>` — glob patterns for source files.
- `<Output Directory="build" />` — the folder compiled files go to.
- `<Imports>` with `<SearchPath>` and `<Alias>` — extra folders to search for imports, and short names for longer paths.
- `<Dependencies>` with `<Package>` — [packages](#packages) with name, version range and git source.

A search path or an alias may point outside the project's folder (`<SearchPath>../shared/lib</SearchPath>`, `<Alias Name="@shared" Path="../shared/lib" />`). `--build`, `--compile` and a direct run of a script below the `.mtproj` all use it. Every other import must stay inside the project. In the editor a file has the nearest `.mtproj` above it too; the [language server](language-server.md#projects) reads only what lies inside the opened folder or the project's own folder, so open a folder that holds both.

### Escaping special characters

Project and workspace files follow standard XML escaping. Attribute values may use double or single quotes. Inside attribute values and element text:

- Write `&` as `&amp;`, `<` as `&lt;` and `>` as `&gt;`. Inside a quoted value, write that quote character as `&quot;` or `&apos;`.
- Numeric character references such as `&#38;` and `&#x26;` are decoded too.
- A bare `&` or an unknown entity such as `&nbsp;` is a parse error. The error names the attribute or element and the line.

For example, a project called `Tom & Jerry's Game` is written as `Name="Tom &amp; Jerry's Game"`. `mType --init`, `--add` and `mtpm add` escape the values they write for you.

### Names

A name is part of file names (`<name>.exe`, `<name>.mtcLib`), so the name of a project and of a `<Package>` must be one that every system can write to a file. It cannot have `/ \ : * ? " < > |` or a control character, start with a space, end with a space or a dot, or be a device of Windows (`CON`, `NUL`, `COM1`, ...). `@scope/name` is allowed: a folder and a file name. A version follows the same rule. The error names the place in the project file:

```text
error[MT-E6002]: Project name 'a:b' has ':', which no file name can have
  --> app.mtproj:1:16
```

`mType --init` refuses such a name too, and `mtpm` takes letters, digits, `_` and `-` only.

## Bootstrap a Project

```bash
mType --init MyApp "src/**/*.mt"
```

This produces `MyApp.mtproj` with `src/**/*.mt` as an include glob.

Add or remove patterns later:

```bash
mType --add    "tests/**/*.mt" MyApp.mtproj
mType --remove "tests/legacy/**" MyApp.mtproj
```

## Build

```bash
# Compile all sources, and write a .mtc for each file a run can start with
mType --build MyApp.mtproj

# Bundle into a single .mtcLib library
mType --build --lib MyApp.mtproj

# Build a standalone native executable
mType --build --exe MyApp.mtproj

# Build a standalone executable for a GUI/windowed app (no console window on Explorer launch, Windows-only effect)
mType --build --exe --gui MyApp.mtproj
```

`--build` compiles every source file and reports its errors. A `.mtc` holds the file and all it imports, so a file gets none when nothing would start with it: another source file imports it, and it only declares classes, interfaces, functions or annotations. The output says where each file is, and how many were written:

```text
Written: /app/build/src/Main.mtc (2114 instructions, 31 classes)
No .mtc for /app/src/Shapes.mt: the files that import it have it

Build succeeded
  Compiled: 2 files
  Written:  1 .mtc
```

`mType --compile <file>` writes the `.mtc` of any file.

### Clean

`mType --clean MyApp.mtproj` deletes the output folder. A project may build into a folder outside its own (`<Output Directory="../out" />`), but `--clean` deletes only below the project folder: it refuses a folder outside, also when a link leads there, the `libs` folder with the project's compiled packages, and a folder that holds `.mt`, `.mtproj` or `.mtworkspace` files, which no build writes. For a workspace it deletes nothing when it refuses the folder of one member.

## Packages

A `<Package>` of a project is there as source or as a compiled library.

- **Source**: `mtpm install` puts it into `mt_modules/@<name>`, and files import it by path, `from "@name/File.mt"`. It is compiled into the program. See [Package Manager](package-manager.md).
- **Compiled**: a `.mtcLib` that `mType --build --lib` wrote. A file uses it with [`import lib "Name";`](../language/imports.md#compiled-libraries).

```xml
<Dependencies>
  <Package Name="Cells" Version="^1.0.0" />
</Dependencies>
```

`--build`, `--compile` and a run of a script below the `.mtproj` look for a compiled package, and for the packages it needs itself, in this order:

1. `~/.mtype/registry/<name>/<version>/`
2. the `libs` folder beside the `.mtproj`
3. `~/.mtype/libs`
4. the folders in the environment variable `MTCPATH` (separated by `;` on Windows, by `:` elsewhere)
5. the project's `<SearchPath>`s

The first place that has a version the project asks for gives the highest one it has. In a folder, `<name>-<version>.mtcLib` comes before `<name>.mtcLib`. A version in `mtproj.lock` comes before the one in the project file. When no place has a fitting version, the error names the files that were found and their versions, and the damaged ones.

A build needs every package. A script runs with those that are there: `mType` warns of the others, and an `import lib` of one of them is the error that says why.

### Versions

The `Version` of a `<Package>` has one of these forms, for `mType` and for `mtpm`:

| Form | Versions |
|---|---|
| `1.2.3`, `=1.2.3` | this one |
| `1.2`, `1.2.x` | every `1.2` |
| `1`, `1.x` | every `1` |
| `^1.2.3` | `1.2.3` and later, below `2.0.0` |
| `~1.2.3` | `1.2.3` and later, below `1.3.0` |
| `>=1.2.3`, `>1.2.3`, `<=1.2.3`, `<1.2.3` | as compared |
| `>=1.2.3 <2.0.0` | both; a comma may stand between them |
| `^1.2.3 \|\| ^2.0.0` | either |
| `1.2.3-beta` | this one |
| `*`, `latest` | any |

The numbers after `^`, `~` and a comparison may be short too: `^1` is `^1.0.0`. Write `<` as `&lt;` in the project file. A version with a suffix, such as `1.2.3-beta`, comes before `1.2.3` and is in no range of numbers: its own text asks for it, and `*` and `latest` take it when there is no version without a suffix. A compiled library may also have a version of another form, such as `2024a`; its own text asks for it. An empty text, and one with a sign `^ ~ < > = * |` that has none of the forms, is an error at its place in the project file.

### Running with packages

Every way to run a program has its packages: a direct run, `--debug`, `--profile`, `--benchmark=<script.mt>`, a `.mtc` and an executable.

A script that is run directly may use none of them. When one is missing, the run goes on without the project's packages after a warning on stderr; an `import lib` in the script is then an error.

A `.mtc` lists the libraries it was compiled with by name and version, never by path. Running it looks for them in this order:

1. the `libs` folder beside the `.mtc`
2. when there is a `.mtproj` above the `.mtc`: the `libs` folder beside that project file, then its `<SearchPath>`s
3. `~/.mtype/libs`
4. the folders in `MTCPATH`
5. `~/.mtype/registry/<name>/<version>/`

An executable looks into the `libs` folder beside it, then into 3, 4 and 5. The current folder is never searched.

[`Library::load`](../stdlib/reflect.md) looks for the libraries that a library needs in the registry first, then in the folder of that library, then in the folders of the list above, also for a script that is run directly.

The version must be the very one the program was compiled with. A library of another version is passed over, and the error for a missing one lists what was found and where. Another build of the same version is used, with a warning: `library 'Cells' (...) has changed since the program was compiled with it: build the program again`. The build of a project warns too, with `MT-W2004`, when one of its libraries was compiled with another build of a library that it uses.

To hand on a compiled program, copy the `.mtc` and a `libs` folder with the libraries it needs.

## Native Executables

`--build --exe` embeds compiled bytecode into a launcher binary (`mtype-launcher`) and emits a single self-contained executable. End users run it without a separate mType install — the launcher is included in release archives.

A project with compiled packages gets a `libs` folder beside the executable, with all the libraries the program needs; ship it with the executable. The program loads the libraries it was compiled with, and no others in that folder. A program may load more with [`Library::load`](../stdlib/reflect.md).

### The `main` of an Executable

An executable runs the static `main` of the one class marked `@EntryPoint`. It gets the arguments of the command line. Code at the top level of the source files does not run. `main` has one of these two forms, always with the parameter:

```mtype
@EntryPoint
class App {
    public static function main(string[] args): void {
        print("arguments: " + args.length);
    }
}
```

```mtype
@EntryPoint
class App {
    public static function async main(string[] args): Promise<void> {
        for (string name : args) {
            await load(name);       // an async function of the program
        }
    }
}
```

As with a script, the program goes on after `main` while there is [work left](../language/async-await.md#when-a-program-ends), and an error that nothing catches ends it with exit code 1.

### `--gui` (windowed-subsystem launcher)

Adding `--gui` selects an alternative launcher, `mtype-launcher-gui`, built with `/SUBSYSTEM:WINDOWS` on Windows. Use it for GUI apps (e.g. SFML/ImGui projects) so double-clicking the produced exe from Explorer doesn't open a stray console window alongside the actual app window.

- `--gui` requires `--exe`; using it without `--exe` is an error.
- On Linux/macOS there is no subsystem concept; `--gui` is accepted but the resulting binary behaves the same as `--exe`.
- The plain console launcher remains the default — keep using `--build --exe` (no `--gui`) for CLI programs that rely on `print()` output when run from a terminal.

## Inspecting Dependencies

```bash
mType --deps           MyApp.mtproj
mType --deps --json    MyApp.mtproj
mType --deps --dot     MyApp.mtproj
mType --deps --cycles  MyApp.mtproj
mType --deps --why src/foo.mt MyApp.mtproj
```

The tree starts at the files that no other file imports. Files that only import each other have no such file, so the tree starts at the first of them by name. `(*)` marks a file that was printed before.

## `.mtworkspace`

A workspace lists multiple projects that share a build directory.

```bash
mType --init-workspace MyMonorepo
```

Edit `MyMonorepo.mtworkspace` to add `<members>` referencing each `.mtproj`.

## See Also

- [Package Manager](package-manager.md)
- [CLI Reference](reference.md)

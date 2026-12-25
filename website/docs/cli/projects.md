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

A search path or an alias may point outside the project's folder (`<SearchPath>../shared/lib</SearchPath>`, `<Alias Name="@shared" Path="../shared/lib" />`). `--build`, `--compile` and a direct run of a script below the `.mtproj` all use it. Every other import must stay inside the project. The language server reads only what lies inside the opened folder, so open a folder that holds both.

### Escaping special characters

Project and workspace files follow standard XML escaping. Attribute values may use double or single quotes. Inside attribute values and element text:

- Write `&` as `&amp;`, `<` as `&lt;` and `>` as `&gt;`. Inside a quoted value, write that quote character as `&quot;` or `&apos;`.
- Numeric character references such as `&#38;` and `&#x26;` are decoded too.
- A bare `&` or an unknown entity such as `&nbsp;` is a parse error. The error names the attribute or element and the line.

For example, a project called `Tom & Jerry's Game` is written as `Name="Tom &amp; Jerry's Game"`. `mType --init`, `--add` and `mtpm add` escape the values they write for you.

### Names

A name is part of file names (`<name>.exe`, `<name>.mtcLib`), so the name of a project and of a `<Package>` must be one that every system can write to a file. It cannot have `/ \ : * ? " < > |` or a control character, start with a space, end with a space or a dot, or be a device of Windows (`CON`, `NUL`, `COM1`, ...). `@scope/name` is allowed: a folder and a file name. A version follows the same rule. The error names the place in the project file:

```text
app.mtproj:1:16: Project name 'a:b' has ':', which no file name can have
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
# Compile all sources to .mtc files
mType --build MyApp.mtproj

# Bundle into a single .mtcLib library
mType --build --lib MyApp.mtproj

# Build a standalone native executable
mType --build --exe MyApp.mtproj

# Build a standalone executable for a GUI/windowed app (no console window on Explorer launch, Windows-only effect)
mType --build --exe --gui MyApp.mtproj
```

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

In a folder, `<name>-<version>.mtcLib` comes before `<name>.mtcLib`. A version in `mtproj.lock` comes before the range in the project file. A library found must have a version the project asks for; the error names the file and both versions.

## Native Executables

`--build --exe` embeds compiled bytecode into a launcher binary (`mtype-launcher`) and emits a single self-contained executable. End users run it without a separate mType install — the launcher is included in release archives.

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

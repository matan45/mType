---
title: Package Manager (mtpm)
sidebar_position: 3
---

# `mtpm` — Package Manager

mType ships with `mtpm`, a git-source package manager. Dependencies are declared in `.mtproj` and resolved from git URLs (e.g. `github:owner/repo`) — there is no central registry yet.

## Common Commands

```bash
mtpm install [project.mtproj]
mtpm add <pkg>@<ver> [--source github:user/repo]
mtpm remove <pkg>
mtpm list
mtpm init <name> <version>
mtpm --help
mtpm --version
```

## Adding a Dependency

```bash
mtpm add Logger@^1.0.0 --source github:owner/Logger
```

This clones the source into `mt_modules/` and writes a `<Package>` entry into your `.mtproj`. When the project lists the package already, its entry gets the new version, and the new source if you name one. The package gets the highest version of the range, also when another one is locked. The other packages keep their versions as long as those fit, as in an install. When the package cannot be installed, the `.mtproj` stays as it is.

The version may be a range: see [the forms](projects.md#versions). Quote it when the shell has a meaning for its characters: `mtpm add "Logger@>=1.0.0 <2.0.0"`.

## Installing

```bash
mtpm install
```

Resolves and pulls every declared dependency, respecting version ranges.

The versions are written to `mtproj.lock`. The next install takes them from there: a locked version stays while it is in every range that asks for the package, of the project file and of the other packages. When a range has changed or a package is new, only the packages change that have to; one that the lock file does not have, or not in a version that fits, gets the highest version that all the ranges allow. When there is no such version, the packages that ask for it are looked up again too. Packages in `mt_modules/` that no declared dependency needs are removed. `mtpm install --force-resolve` ignores the lock file: it looks the versions up again and copies every package, also one whose version stays the same.

## Removing

```bash
mtpm remove Logger
```

Takes the package out of your `.mtproj`, `mt_modules/` and `mtproj.lock`, together with the packages that only it needed. The other packages keep their versions. The files of a package that another one still needs stay.

## Listing

```bash
mtpm list
```

Shows the resolved tree of installed packages.

## Authoring a Package

An mType package repo should contain an `mtpkg.json` manifest at the repo root.
Create one with:

```bash
mtpm init mylib 1.0.0
```

This creates a minimal manifest:

```json
{
  "name": "mylib",
  "version": "1.0.0",
  "source": "src"
}
```

The `source` field points to the package source directory. When the package is installed into `mt_modules/`, mType exposes that source directory as an import alias.

For example, an installed package named `mylib` with `"source": "src"` can be imported by consumers through the generated `@mylib` alias.

### Manifest Fields

```json
{
  "name": "mylib",
  "version": "1.0.0",
  "description": "My mType library",
  "source": "src",
  "library": "build/mylib.mtcLib",
  "dependencies": {
    "otherlib": "^1.0.0"
  }
}
```

| Field | Required | Meaning |
|---|---:|---|
| `name` | Yes | Package name. Also used for the `@name` import alias under `mt_modules/`. |
| `version` | Yes | Semantic version, for example `1.0.0`. |
| `description` | No | Human-readable package description. |
| `source` | No | Source directory inside the package. Defaults to `src`. |
| `library` | No | Optional compiled `.mtcLib` path. |
| `dependencies` | No | Map of package names to version ranges. |

### Git Package Flow

For a package hosted on GitHub:

1. Add `mtpkg.json` at the repo root.
2. Put package sources under the manifest's `source` directory, usually `src/`.
3. Commit the package.
4. Tag the version:

```bash
git tag v1.0.0
git push --tags
```

`mtpm` accepts either `v1.0.0` or `1.0.0` tags when fetching a git package.

Consumers can then add the package with:

```bash
mtpm add mylib@^1.0.0 --source github:owner/mylib
```

### Local Publish

`mtpm publish` copies the package described by `mtpkg.json` into the local registry:

```bash
mtpm publish
```

The default local registry is:

```text
~/.mtype/registry
```

Set `MTYPE_REGISTRY` to use another registry directory.

Useful publish options:

```bash
mtpm publish --force
mtpm publish --git-tag
```

- `--force` overwrites an existing local registry entry for the same package version.
- `--git-tag` creates a `v<version>` git tag, for example `v1.0.0`.

## Source Format

Sources can be:

- `github:user/repo` — shorthand for `https://github.com/user/repo.git`
- A full git URL: `https://...`, `git@...`
- A relative path for local development

## Roadmap

A central registry is on the roadmap. Until then, packages live wherever you can clone them with git.

## See Also

- [Projects & Workspaces](projects.md)

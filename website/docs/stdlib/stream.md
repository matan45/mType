---
title: Stream API
sidebar_position: 4
---

# Stream API

`lib/stream/Stream.mt` is a lazy, single-use pipeline in the style of Java
streams and LINQ. Nothing runs before a terminal operation.

## Building a Stream

- `collection.stream()` on any `Collection<T>` (also through a `List<T>`,
  `Set<T>` or `Collection<T>` variable); `map.stream()` streams a `HashMap`'s
  keys.
- `Streams::of<T>(T[] elements)`, `Streams::empty<T>()`,
  `Streams::range(int, int)` (end exclusive), `Streams::rangeClosed(int, int)`,
  `Streams::fromIterable<T>(Iterable<T>)`.
- `Streams::concat<T>(first, second)`, and the infinite sources
  `Streams::iterate<T>(seed, next)` and `Streams::generate<T>(supplier)` (end
  them with `limit` or `takeWhile`).

```mtype
print(Streams::iterate<Int>(new Int(1), x -> new Int(x.getValue() * 2)).limit(10).joinToString(" "));
// 1 2 4 8 16 32 64 128 256 512
```
<sub>From `stream/pass/streamIterateLimit.mt`.</sub>

## Rules

- A stream is used once: any second operation on it, intermediate or
  terminal, throws `IllegalStateException` ("Stream has already been operated
  upon or closed").
- Arguments are checked when the operation is called: a `null` function or a
  negative `limit` / `skip` throws `IllegalArgumentException`, and the stream
  stays usable.
- `filter` and `distinct` never read ahead, so `filter(p).limit(k)` calls `p`
  on no element after the k-th match.
- Every terminal operation closes the source, also when a lambda throws.

## Intermediate Operations

| Operation | Notes |
|---|---|
| `filter(Predicate<T>)` | |
| `map<R>(Function<T, R>)`, `flatMap<R>(Function<T, Stream<R>>)` | |
| `distinct()`, `distinctBy<K>(Function<T, K>)` | `equals` / `hashCode`; first occurrence kept |
| `sorted()` | Natural order; elements must implement `Comparable`, else `ClassCastException` |
| `sorted(Comparator<T>)`, `sortedBy<K>(Function<T, K>)` | Stable; sorts on the first pull |
| `limit(int)`, `skip(int)` | |
| `takeWhile(Predicate<T>)`, `dropWhile(Predicate<T>)` | |
| `peek(Consumer<T>)` | |
| `zip<U, R>(Stream<U>, BiFunction<T, U, R>)` | Ends with the shorter stream |
| `chunk(int)` | `Stream<T[]>`, the last array shorter |

## Terminal Operations

| Operation | Result |
|---|---|
| `forEach(Consumer<T>)` | |
| `toArray(): T[]`, `iterator(): Iterator<T>` | |
| `count(): int` | |
| `anyMatch`, `allMatch`, `noneMatch(Predicate<T>): bool` | |
| `findFirst(): T?` | Pulls one element |
| `min(Comparator<T>): T?`, `max(Comparator<T>): T?` | `null` when empty |
| `minBy<K>(Function<T, K>): T?`, `maxBy<K>(...)` | First among ties |
| `reduce(BinaryOperator<T>): T?` | `null` when empty |
| `reduce(T identity, BinaryOperator<T>): T` | The identity when empty |
| `fold<R>(R, BiFunction<R, T, R>): R` | Reduce to another type |
| `sumInt(ToIntFunction<T>): int`, `sumFloat(ToFloatFunction<T>): float` | `0` when empty |
| `average(ToFloatFunction<T>): float` | Empty throws `NoSuchElementException` |
| `joinToString(string): string` | `""` when empty |
| `collect<R>(Collector<T, R>): R` | See below |

A `T?` result must be checked before use:

```mtype
Int? f = xs.firstOrNull();
if (f != null) { fs = "" + f.getValue(); }
```
<sub>From `collections/pass/listFirstOrNull.mt`.</sub>

## Collecting

`lib/stream/Collectors.mt` builds single-use collectors: `toList<T>()`,
`toSet<T>()`, `toMap<T, K, V>(keyFn, valueFn)` (a duplicate key throws),
`groupingBy<T, K>(keyFn)`, `partitioningBy<T>(predicate)` (both keys always
present), `counting<T>()`, `joining<T>(separator)`. Through a `Stream<T>`
receiver the result type is not inferred, so write it on the variable:

```mtype
List<Int> evens = xs.stream().filter(x -> x.getValue() % 2 == 0).collect(Collectors::toList<Int>());
```
<sub>From `stream/pass/collectToList.mt`.</sub>

```mtype
Map<Int, List<Int>> byMod = Streams::of<Int>(nums).collect(Collectors::groupingBy<Int, Int>(x -> new Int(x.getValue() % 3)));
```
<sub>From `stream/pass/collectGroupingByNativeKey.mt`.</sub>

`groupingBy` and `toMap` return a `LinkedHashMap`: groups and entries come in
the order of the first element with each key, so they print in a stable order
(`{1=[1, 4, 7], 2=[2, 5], 0=[3, 6]}` above).

A custom collector implements `Collector<T, R>` (`lib/stream/Collector.mt`):
`accumulate(T item): void` receives each element in order, and
`finish(): R` returns the result after the last one. `collect` calls each
collector once; the library's collectors throw `IllegalStateException` when
reused.

## See Also

- [Collections](collections.md)
- [Language / Lambdas](../language/lambdas.md)

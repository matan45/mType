---
title: Collections
sidebar_position: 3
---

# Collections

`lib/collections/` provides the core data structures. In this repository the
library lives at `mType/tests/testFiles/lib/`; a script imports it with a path
relative to itself (the fixtures use `../../lib/...`).

| Type | File | Implements | Notes |
|---|---|---|---|
| `ArrayList<T>` | `collections/ArrayList.mt` | `List<T>` | Array-backed; `new ArrayList<T>(initialCapacity)` |
| `LinkedList<T>` | `collections/LinkedList.mt` | `List<T>`, `Deque<T>` | Doubly linked |
| `HashSet<T>` | `collections/HashSet.mt` | `Set<T>` | Open addressing |
| `HashMap<K, V>` | `collections/HashMap.mt` | `Map<K, V>` | Open addressing |
| `ArrayQueue<T>` | `collections/ArrayQueue.mt` | `Queue<T>` | Ring buffer, FIFO |
| `Stack<T>` | `collections/Stack.mt` | `Deque<T>` | Front = top, rear = bottom |

Type arguments are classes: use `Int`, `Float`, `Bool`, `String` (from
`lib/primitives/`) rather than `int`, `float`, `bool`, `string`.

Behaviour shared by all of them is written once in the abstract bases
`AbstractCollection`, `AbstractList`, `AbstractSet` and `AbstractMap`.

## Errors

Misuse throws a typed exception from `lib/exceptions/`; nothing is printed.

| Situation | Exception |
|---|---|
| `null` element or key | `IllegalArgumentException` |
| Index out of range (`get`, `set`, `removeAt`, `insert`, `subList`) | `IndexOutOfBoundsException` |
| `first`, `last`, `pop`, `peek`, `dequeue`, `removeFirst`, `removeLast`, `peekFirst`, `peekLast` on an empty collection | `NoSuchElementException` |
| `next()` on an exhausted iterator | `NoSuchElementException` |

The `...OrNull` methods (`firstOrNull`, `lastOrNull`, `peekOrNull`,
`peekFirstOrNull`, `peekLastOrNull`) return `null` instead of throwing.

## `Collection<T>` (all six except `HashMap`)

| Method | Notes |
|---|---|
| `add(T item): bool` | |
| `remove(T item): bool` | First occurrence |
| `clear(): void` | |
| `contains(T item): bool` | |
| `size(): int` | |
| `isEmpty(): bool` | `empty()` is the deprecated alias |
| `addAll(T[] items): void` | From an array |
| `addRange(Iterable<T> items): bool` | From any iterable; true if changed |
| `containsAll(Iterable<T> items): bool` | |
| `removeAll(Iterable<T> items): bool` | Every occurrence; true if changed |
| `retainAll(Collection<T> items): bool` | True if changed |
| `removeIf(Predicate<T> filter): bool` | True if changed |
| `forEach(Consumer<T> action): void` | In iteration order |
| `stream(): Stream<T>` | See [Stream API](stream.md) |
| `iterator(): Iterator<T>`, `toArray(): T[]` | From `Iterable<T>` |
| `equals(Object other): bool`, `hashCode(): int`, `toString(): string` | Lists: ordered; sets: unordered; `"[a, b, c]"` |

The bulk operations read a snapshot of their argument, so `xs.removeAll(xs)`
empties `xs` and `xs.addRange(xs)` doubles it.

## `List<T>` (`ArrayList`, `LinkedList`)

| Method | Notes |
|---|---|
| `get(int index): T`, `set(int index, T item): void` | |
| `insert(int index, T item): void` | `index == size()` appends |
| `removeAt(int index): bool` | |
| `indexOf(T item): int`, `lastIndexOf(T item): int` | `-1` when absent |
| `first(): T`, `last(): T` | Throw on empty |
| `firstOrNull(): T?`, `lastOrNull(): T?` | `null` on empty |
| `reverse(): void` | |
| `subList(int fromIndex, int toIndex): List<T>` | A copy, not a view |
| `sort(Comparator<T> comparator): void` | Stable; `sortWith` is the older name |

`LinkedList` also has `removeEvery(T item): int` (it was `removeAll(T)`) and
`addAt(int, T)` (older name of `insert`).

```mtype
List<Int> a = new ArrayList<Int>();
List<Int> b = new LinkedList<Int>();
fill(a);
fill(b);
a.sort((x, y) -> x.getValue() - y.getValue());
b.sort((x, y) -> y.getValue() - x.getValue());
print("ArrayList ascending: " + a.toString());   // [1, 2, 3, 4, 5]
print("LinkedList descending: " + b.toString()); // [5, 4, 3, 2, 1]
```
<sub>From `collections/pass/listSortComparator.mt`.</sub>

## `Set<T>` (`HashSet`)

`union`, `intersection`, `difference` (each returns a new set),
`isSubsetOf`, `isSupersetOf`, plus `Collection<T>`.

## `Queue<T>` (`ArrayQueue`) and `Deque<T>` (`LinkedList`, `Stack`)

| Queue | Deque |
|---|---|
| `enqueue(T)`, `dequeue(): T`, `peek(): T`, `peekOrNull(): T?` | `addFirst`, `removeFirst`, `peekFirst`, `peekFirstOrNull`, `addLast`, `removeLast`, `peekLast`, `peekLastOrNull`, `push`, `pop`, `enqueue` (adds to the rear), `dequeue` (removes from the front) |

## `Map<K, V>` (`HashMap`)

| Method | Notes |
|---|---|
| `put(K key, V value): V` | Previous value, or `null` |
| `get(K key): V` | `null` when absent |
| `remove(K key): bool`, `containsKey(K key): bool`, `containsValue(V value): bool` | |
| `clear(): void`, `size(): int`, `isEmpty(): bool` | `empty()` is the deprecated alias |
| `putAll(Map<K, V> other): void` | |
| `getKeys(): K[]`, `getValues(): V[]` | Array copies |
| `keys(): List<K>`, `values(): List<V>`, `entries(): List<MapEntry<K, V>>` | Snapshots |
| `getOrDefault(K key, V fallback): V` | |
| `putIfAbsent(K key, V value): V?` | The value that was there, or `null` |
| `computeIfAbsent(K key, Function<K, V> mapping): V` | Calls `mapping` at most once, only when absent |
| `computeIfPresent(K key, BiFunction<K, V, V> remap): V?` | Removes the key when `remap` returns `null` |
| `merge(K key, V value, BinaryOperator<V> remap): V` | Inserts, or stores `remap(old, value)` |
| `forEachEntry(BiConsumer<K, V> action): void` | |
| `equals`, `hashCode`, `toString` | Same keys with equal values; `"{k=v}"` |

```mtype
Map<String, Int> counts = new HashMap<String, Int>();
for (int i = 0; i < words.length; i++) {
    counts.merge(new String(words[i]), new Int(1), (a, b) -> new Int(a.getValue() + b.getValue()));
}
```
<sub>From `collections/pass/mapMergeWordCount.mt`.</sub>

```mtype
Map<String, List<String>> byLetter = new HashMap<String, List<String>>();
for (int i = 0; i < words.length; i++) {
    String w = new String(words[i]);
    String first = w.substring(0, 1);
    List<String> group = byLetter.computeIfAbsent(first, k -> new ArrayList<String>());
    group.add(w);
}
```
<sub>From `collections/pass/mapGroupingIdiom.mt`.</sub>

## Ordering

`Int`, `Float`, `String` and `Bool` implement `Comparable<Self>`. `Float`
orders NaN after every number; `String` orders by byte; `Bool` puts `false`
first. `lib/functional/Comparators.mt` builds comparators:

```mtype
rows.sort(Comparators::thenComparing<Row>(
    Comparators::comparing<Row, String>(r -> new String(r.team)),
    Comparators::comparing<Row, Int>(r -> new Int(r.score))));
```
<sub>From `collections/pass/comparatorsThenComparing.mt`.</sub>

`naturalOrder<T>()`, `reverseOrder<T>()`, `comparing<T, K>(keyFn)`,
`reversed<T>(comparator)`, `thenComparing<T>(first, second)`. Every sort is the
stable merge sort in `lib/utils/SortUtils.mt`.

## See Also

- [Stream API](stream.md)
- [Language / Generics](../language/generics.md)

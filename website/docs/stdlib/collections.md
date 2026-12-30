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
| `ArrayDeque<T>` | `collections/ArrayDeque.mt` | `Deque<T>` | Growable ring buffer; O(1) at both ends |
| `PriorityQueue<T>` | `collections/PriorityQueue.mt` | `Queue<T>` | Binary heap; smallest first |
| `LinkedHashMap<K, V>` | `collections/LinkedHashMap.mt` | `Map<K, V>` | Insertion order |
| `LinkedHashSet<T>` | `collections/LinkedHashSet.mt` | `Set<T>` | Insertion order |
| `TreeMap<K, V>` | `collections/TreeMap.mt` | `SortedMap<K, V>` | AVL tree; key order |
| `TreeSet<T>` | `collections/TreeSet.mt` | `SortedSet<T>` | AVL tree; sorted order |

Every `Deque<T>` is a `Queue<T>`. Factories, read-only views and helpers are
in `lib/utils/` (see [Factories and utilities](#factories-and-utilities)).

Type arguments are classes: use `Int`, `Float`, `Bool`, `String` (from
`lib/primitives/`) rather than `int`, `float`, `bool`, `string`.

Behaviour shared by all of them is written once in the abstract bases
`AbstractCollection`, `AbstractList`, `AbstractSet` and `AbstractMap`.

## Errors

Misuse throws a typed exception from `lib/exceptions/`; nothing is printed.

| Situation | Exception |
|---|---|
| `null` element or key | `IllegalArgumentException` |
| Index out of range (`get`, `set`, `removeAt`, `add(index, item)`, `subList`) | `IndexOutOfBoundsException` |
| `first`, `last`, `pop`, `peek`, `dequeue`, `removeFirst`, `removeLast`, `peekFirst`, `peekLast` on an empty collection | `NoSuchElementException` |
| `next()` on an exhausted iterator | `NoSuchElementException` |

The `...OrNull` methods (`firstOrNull`, `lastOrNull`, `peekOrNull`,
`peekFirstOrNull`, `peekLastOrNull`) return `null` instead of throwing.

## `Collection<T>` (every collection except the maps)

| Method | Notes |
|---|---|
| `add(T item): bool` | |
| `remove(T item): bool` | First occurrence |
| `clear(): void` | |
| `contains(T item): bool` | |
| `size(): int` | |
| `isEmpty(): bool` | |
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
| `add(int index, T item): void` | Inserts; `index == size()` appends. `add(T)` still appends: the two are told apart by argument count |
| `removeAt(int index): T` | Returns the removed element |
| `indexOf(T item): int`, `lastIndexOf(T item): int` | `-1` when absent |
| `first(): T`, `last(): T` | Throw on empty |
| `firstOrNull(): T?`, `lastOrNull(): T?` | `null` on empty |
| `reverse(): void` | |
| `subList(int fromIndex, int toIndex): List<T>` | A copy, not a view |
| `sort(Comparator<T> comparator): void` | Stable |

`LinkedList` also has `removeEvery(T item): int` (it was `removeAll(T)`).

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

## `Set<T>` (`HashSet`, `LinkedHashSet`, `TreeSet`)

`union`, `intersection`, `difference` (each returns a new set of the same
kind), `isSubsetOf`, `isSupersetOf`, plus `Collection<T>`. Sets are equal when
they hold the same elements, whatever their kind.

`TreeSet<T>` is also a `SortedSet<T>`: `first()`, `last()` (throw when
empty), `floor(T)`, `ceiling(T)`, `lower(T)`, `higher(T)` (`T?`, `null` when
there is none).

## `Queue<T>` (`ArrayQueue`, `PriorityQueue`) and `Deque<T>` (`ArrayDeque`, `LinkedList`, `Stack`)

`Deque<T> extends Queue<T>`: every deque can be held as a queue.

| Queue | Deque (adds) |
|---|---|
| `enqueue(T)` (rear), `dequeue(): T` (front), `peek(): T` (front), `peekOrNull(): T?` | `addFirst`, `removeFirst`, `peekFirst`, `peekFirstOrNull`, `addLast`, `removeLast`, `peekLast`, `peekLastOrNull`, `push`, `pop` (both at the front) |

- `ArrayDeque<T>` is the general choice for a stack or a queue. `Stack<T>`
  also implements the whole `Deque`, but its bottom (rear) operations are O(n).
- `PriorityQueue<T>` dequeues the smallest element by its comparator:
  `new PriorityQueue<T>(comparator)` or `PriorityQueue::natural<U>()`. Its
  iteration and `toArray()` order is unspecified (heap order).

FIFO throughput through `Queue<Int>`, 200000 rounds (`benchmarks/queue_*_hot.mt`,
median of 7):

| | `ArrayDeque` | `ArrayQueue` | `LinkedList` |
|---|---|---|---|
| JIT | 651 ms | 650 ms | 1864 ms |
| `--no-jit` | 1729 ms | 1763 ms | 4283 ms |

## `Map<K, V>` (`HashMap`, `LinkedHashMap`, `TreeMap`)

- `HashMap` iteration order is unspecified. `LinkedHashMap` iterates in
  insertion order (re-putting a key keeps its place; remove then put moves it
  to the end). `TreeMap` iterates in key order.
- Maps are equal when they hold the same mappings, whatever their kind.
- `get` and `put` return `V`, `null` when the key is absent (as in Java).
- `LinkedHashMap` is written in mType; for `Int` keys it is slower than
  `HashMap`, whose `Int`/`Float`/`Bool`/`String` keys run on a native store
  (benchmark below).
- A key may be an instance of a subclass of `K`: `HashMap<Animal, V>` takes a
  `Dog`, which is found again by its own `equals` and `hashCode`.
- `TreeMap<K, V>` is also a `SortedMap<K, V>`: `firstKey()`, `lastKey()`
  (throw when empty), `floorKey`, `ceilingKey`, `lowerKey`, `higherKey`
  (`K?`). Construct with a comparator or `TreeMap::natural<K, V>()`.

| Method | Notes |
|---|---|
| `put(K key, V value): V` | Previous value, or `null` |
| `get(K key): V` | `null` when absent |
| `remove(K key): bool`, `containsKey(K key): bool`, `containsValue(V value): bool` | |
| `clear(): void`, `size(): int`, `isEmpty(): bool` | |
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

Int-keyed put/get/remove/getKeys on 2000 keys, 200 rounds
(`benchmarks/map_*_int_hot.mt`, median of 7):

| | `HashMap` | `LinkedHashMap` | factor |
|---|---|---|---|
| JIT | 376 ms | 1297 ms | 3.4x |
| `--no-jit` | 627 ms | 3120 ms | 5.0x |

`LinkedHashMap` pays for its insertion order with a second structure (a
`HashMap<K, Int>` index into ordered arrays) and runs its own methods in mType
code. Use it when the order matters; for `Int`/`String` keys without an order
requirement, `HashMap` is several times faster.

## Factories and utilities

Interfaces hold no static methods, so the factories are classes in
`lib/utils/`. There is no varargs syntax; an array literal stands in, and in
these typed positions it boxes its elements.

| Class | Methods |
|---|---|
| `Lists` | `of<T>(T[])`, `empty<T>()`, `copyOf<T>(Iterable<T>)`, `unmodifiable<T>(List<T>)` |
| `Sets` | `of<T>(T[])` (a duplicate throws), `empty<T>()`, `copyOf<T>(Iterable<T>)`, `unmodifiable<T>(Set<T>)` |
| `Maps` | `entry<K, V>(k, v)`, `ofEntries<K, V>(MapEntry<K, V>[])` (a duplicate key throws), `copyOf<K, V>(Map<K, V>)`, `unmodifiable<K, V>(Map<K, V>)` |
| `Collections` | `sort(List<T>)` (natural order), `binarySearch(List<T>, T, Comparator<T>)`, `shuffle(List<T>, Random)`, `min` / `max(Collection<T>, Comparator<T>): T?`, `reverse`, `fill`, `frequency` |
| `Arrays` | `asList(T[])` (a new `ArrayList`), `copyOf(T[], int)`, `copyOfRange(T[], int, int)`, `fill(T[], T)`, `indexOf(T[], T)` |

`of`, `empty` and `copyOf` return unmodifiable collections over a private
copy; `unmodifiable` returns a read-only view that shows later changes to the
wrapped collection. Every mutating method of either throws
`UnsupportedOperationException`. `binarySearch` returns the index, or
`-(insertion point) - 1` when the key is absent. `shuffle` takes a seeded
generator, `new Random(seed)`, so the same seed gives the same order.

```mtype
List<Int> xs = Lists::of<Int>([3, 1, 2]);
Map<String, Int> m = Maps::ofEntries<String, Int>([Maps::entry<String, Int>("one", 1), Maps::entry<String, Int>("two", 2)]);
Collections::shuffle<Int>(list, new Random(42));
```

## JSON

`ArrayList`, `LinkedList`, `HashMap`, `HashSet`, `ArrayQueue` and `Stack`
serialise as JSON collections. `ArrayDeque`, `LinkedHashMap` and
`LinkedHashSet` serialise as plain objects and round-trip. `PriorityQueue`,
`TreeMap` and `TreeSet` hold a comparator, a function value JSON cannot
represent: `Json.serialize` throws `UnsupportedOperationException`.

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

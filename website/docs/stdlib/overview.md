---
title: Overview
sidebar_position: 1
---

# Standard Library Overview

The mType standard library is distributed as a separate repo: [matan45/mTypeLib](https://github.com/matan45/mTypeLib). Its sources are mirrored under `mType/tests/testFiles/lib/` so the test runner can import them.

Imports against the standard library look like:

```mtype
import * from "lib/collections/ArrayList.mt";
import { Int } from "lib/primitives/Int.mt";
import * from "lib/exceptions/Exception.mt";
```

## Modules

| Group | Modules |
|---|---|
| **Core** | `Object`, `Iterable`, `Iterator`, `Collection`, `Comparable`, `Function`, `BiFunction`, `Consumer`, `BiConsumer`, `Predicate`, `Supplier`, `Comparator`, `Comparators`, `BinaryOperator`, `ToIntFunction`, `ToFloatFunction` |
| **Primitives** | `Int`, `Float`, `Bool`, `String`, `Box<T>` |
| **Collections** | `ArrayList<T>`, `LinkedList<T>`, `HashSet<T>`, `HashMap<K,V>`, `ArrayQueue<T>`, `Stack<T>`; interfaces `List`, `Set`, `Map`, `Queue`, `Deque`; bases `AbstractCollection`, `AbstractList`, `AbstractSet`, `AbstractMap` |
| **Stream API** | `Stream<T>` (lazy, single-use), `Streams` (sources), `Collector<T, R>` and `Collectors` |
| **Exceptions** | `Exception`, `RuntimeException`, `IllegalArgumentException`, `IllegalStateException`, `IndexOutOfBoundsException`, `NoSuchElementException`, `UnsupportedOperationException`, `NullPointerException`, `ClassCastException`, `ClassNotFoundException` |
| **Math** | `Vec2f`, `Vec3f`, `Vec4f`, `Matrix3f`, `Matrix4f`, `Quaternion`, `Random` |
| **Network** | `Http`, `HttpRequest`, `HttpResponse`, `TcpSocket`, `TcpServer`, `JsonApi` |
| **Reflection** | `Class`, `Method`, `Field`, `Constructor`, `Parameter`, `Annotation`, `Modifier`, `Library`, `Array` |
| **JSON** | `Json` |
| **Testing — `mtest`** | `TestSuite`, `TestRunner`, `Assertions`, lifecycle annotations (`@Test`, `@BeforeEach`, …) |

The functions for async code, `delay`, `delayReject` and `blockOn`, are built in and need no import: see [Async / Await](../language/async-await.md#timers).

Detailed pages:

- [Primitives](primitives.md) — `Int`, `Float`, `Bool`, `String`, `Box<T>`
- [Collections](collections.md) — `ArrayList`, `LinkedList`, `HashSet`, `HashMap`, `ArrayQueue`, `Stack`
- [Stream API](stream.md)
- [Exceptions](exceptions.md)
- [Math](math.md)
- [Networking](net.md)
- [Reflection](reflect.md)
- [JSON](json.md)
- [`mtest` Testing Framework](mtest.md)

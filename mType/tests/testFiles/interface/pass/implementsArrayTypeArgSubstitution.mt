// MYT-595: an array type inside generic arguments (`Box<T[]>`) is substituted
// correctly by the implements-check, both for a directly implemented interface
// and through a parent interface. TypeSubstitutionService::resolveGenericType
// used to split the type at the FIRST `[`, so `Box<T[]>` with T = Int became
// `Box<>[]>`, and a correct `fill(Box<Int[]> target)` was rejected.
// MYT-599: `new Box<Int[]>(...)` keeps its array type argument, so fill() is
// now called with a real `Box<Int[]>` through both interfaces.

import * from "../../lib/primitives/Box.mt";
import * from "../../lib/primitives/Int.mt";

interface Filler<T> {
    function fill(Box<T[]> target): int;
}

interface CountingFiller<E> extends Filler<E> {
    function count(): int;
}

class Direct implements Filler<Int> {
    public constructor() {}
    public function fill(Box<Int[]> target): int { return 1; }
}

class ViaParent implements CountingFiller<Int> {
    public constructor() {}
    public function fill(Box<Int[]> target): int { return 2; }
    public function count(): int { return 3; }
}

Filler<Int> d = new Direct();
CountingFiller<Int> v = new ViaParent();
print(v.count());
Int[] arr = new Int[2];
print(d.fill(new Box<Int[]>(arr)));
print(v.fill(new Box<Int[]>(arr)));
print("compiled");

// Expected output:
// 3
// 1
// 2
// compiled

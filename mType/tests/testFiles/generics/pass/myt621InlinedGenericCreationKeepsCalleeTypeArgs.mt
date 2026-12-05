// MYT-621 (item 4): `new Box<T>()` in a method the JIT inlines binds T
// against the callee's receiver, not against the caller's frame.
// An inlined body has no call frame of its own, so the creation resolved T
// with the caller's bindings: here the caller is a method of Caller<String>,
// so past the JIT threshold `maker.fresh()` (Maker<Int>) returned a
// Box<String>. The counts below were 500 and 1 under the JIT, 3000 and 3000
// with --no-jit.
// A callee that creates an object with one of its own type parameters is no
// longer inlined.

import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/String.mt";

class Box<T> {
    public T? item;
    public constructor() { }
}

class Maker<T> {
    public constructor() { }
    public function fresh(): Box<T> { return new Box<T>(); }
}

// A generic method: its own T, bound by the call.
class Factory {
    public constructor() { }
    public function <T> make(): Box<T> { return new Box<T>(); }
}

// The caller has its own T, bound to String; the callees' T is Int.
class Caller<T> {
    public constructor() { }

    public function countFromMaker(Maker<Int> maker, int n): int {
        int hits = 0;
        for (int i = 0; i < n; i++) {
            Box<Int> b = maker.fresh();
            if (b isClassOf Box<Int>) { hits = hits + 1; }
        }
        return hits;
    }

    public function countFromFactory(Factory factory, int n): int {
        int hits = 0;
        for (int i = 0; i < n; i++) {
            Box<Int> b = factory.make<Int>();
            if (b isClassOf Box<Int>) { hits = hits + 1; }
        }
        return hits;
    }
}

Caller<String> caller = new Caller<String>();
Maker<Int> maker = new Maker<Int>();
Factory factory = new Factory();
print("class type parameter: " + caller.countFromMaker(maker, 3000));
print("class type parameter, compiled: " + caller.countFromMaker(maker, 3000));
print("method type parameter: " + caller.countFromFactory(factory, 3000));
print("method type parameter, compiled: " + caller.countFromFactory(factory, 3000));

// Expected output:
// class type parameter: 3000
// class type parameter, compiled: 3000
// method type parameter: 3000
// method type parameter, compiled: 3000

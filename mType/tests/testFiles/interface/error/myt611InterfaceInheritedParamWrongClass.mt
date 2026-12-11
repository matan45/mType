// MYT-611: a method declared by an extended interface is checked through the
// receiver too: `put(T v)` of Base<T>, seen from a Mid<Num>, takes a Num.
// Passing a Tag used to compile.
class Num { public int n; public constructor(int n) { this.n = n; } }
class Tag { public constructor() {} }

interface Base<T> { function put(T v): int; }
interface Mid<E> extends Base<E> { function size(): int; }

class Store implements Mid<Num> {
    public constructor() {}
    public function put(Num v): int { return v.n; }
    public function size(): int { return 1; }
}

Mid<Num> m = new Store();
print(m.put(new Tag()));

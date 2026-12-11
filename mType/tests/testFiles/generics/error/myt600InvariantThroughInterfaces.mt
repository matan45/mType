// MYT-600: generic type arguments are invariant in every position:
// Cache implements Store<Num, Dog, Animal> and Store<K, V, M> extends
// Repo<V, K>, so a Cache is a Repo<Dog, Num>, not a Repo<Num, Dog>.

class Num {
    public int v;
    public constructor(int v) { this.v = v; }
}

class Animal {
    public constructor() {}
}

class Dog extends Animal {
    public constructor() : super() {}
}

interface Repo<K, V> {
    function size(): int;
}

interface Store<K, V, M> extends Repo<V, K> {
}

class Cache implements Store<Num, Dog, Animal> {
    public constructor() {}
    public function size(): int { return 3; }
}

Repo<Num, Dog> repo = new Cache();
print("unreachable");

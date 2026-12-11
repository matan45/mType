// MYT-600: assignments that invariance keeps legal. The source is viewed as
// the target's class along extends/implements before type arguments are
// compared: Cache implements Store<Num, Dog, Animal>, and Store<K, V, M>
// extends Repo<V, K>, so a Cache is a Repo<Dog, Num>. Child extends Base<Num>.
// A diamond, a raw `this` and equal arguments need no comparison.

class Num {
    public int v;
    public constructor(int v) { this.v = v; }
}

class Bx<T> {
    private T v;
    public constructor(T v) { this.v = v; }
    public function get(): T { return this.v; }
    public function put(T v): void { this.v = v; }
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

class Base<T> {
    public constructor() {}
}

class Child extends Base<Num> {
    public constructor() : super() {}
}

class Chain<Item> {
    public constructor() {}
    public function self(): Chain<Item> { return this; }
}

function countAnimals(Bx<Animal> b): int {
    return 1;
}

Repo<Dog, Num> repo = new Cache();
print(repo.size());
Base<Num> base = new Child();
print(base != null);
print(countAnimals(new Bx<Animal>(new Dog())));
Bx<Num> diamond = new Bx<>(new Num(4));
print(diamond.get().v);
Chain<Num> chain = new Chain<Num>();
Chain<Num> same = chain.self();
print(same != null);

// Expected output:
// 3
// true
// 1
// 4
// true

// MYT-600: generic type arguments are invariant in every position: return.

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

function widen(Bx<Dog> dogs): Bx<Animal> {
    return dogs;
}

print("unreachable");

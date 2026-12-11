// MYT-600: generic type arguments are invariant in every position: constructor argument.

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

class Keeper {
    private Bx<Animal> b;
    public constructor(Bx<Animal> b) { this.b = b; }
}

Keeper k = new Keeper(new Bx<Dog>(new Dog()));
print("unreachable");

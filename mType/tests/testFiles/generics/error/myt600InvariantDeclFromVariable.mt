// MYT-600: generic type arguments are invariant in every position:
// a declaration initialized from a variable.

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

Bx<Dog> dogs = new Bx<Dog>(new Dog());
Bx<Animal> animals = dogs;
print("unreachable");

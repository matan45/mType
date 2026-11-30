// MYT-600: generic type arguments are invariant in every position:
// function argument. A same-class argument used to be accepted unchecked.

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

function countAnimals(Bx<Animal> b): int {
    return 1;
}

print(countAnimals(new Bx<Dog>(new Dog())));

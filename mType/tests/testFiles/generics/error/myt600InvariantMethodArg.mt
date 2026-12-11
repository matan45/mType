// MYT-600: generic type arguments are invariant in every position: method argument.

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

class Pen {
    public constructor() {}
    public function keep(Bx<Animal> b): void {}
}

Pen pen = new Pen();
pen.keep(new Bx<Dog>(new Dog()));
print("unreachable");

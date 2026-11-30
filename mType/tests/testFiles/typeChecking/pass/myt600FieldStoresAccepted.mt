// MYT-600: field writes that the new check keeps legal: a generic field
// written from its own type parameter or through a Cell<Num> receiver, an
// interface-typed field, a subclass into a base-class field, null into an
// object field, and an array literal of subclasses.

class Num {
    public int v;
    public constructor(int v) { this.v = v; }
}

interface Shape {
    function area(): int;
}

class Square implements Shape {
    public constructor() {}
    public function area(): int { return 4; }
}

class Animal {
    public constructor() {}
}

class Dog extends Animal {
    public constructor() : super() {}
}

class Cell<T> {
    public T v;
    public constructor() {}
    public function set(T x): void {
        this.v = x;
        v = x;
    }
}

class Holder {
    public Shape shape;
    public Animal pet;
    public Num? maybe;
    public Animal[] pets;
    public constructor() {}
}

Cell<Num> c = new Cell<Num>();
c.v = new Num(4);
c.set(new Num(5));
print(c.v.v);

Holder h = new Holder();
h.shape = new Square();
h.pet = new Dog();
h.maybe = null;
h.pets = [new Dog(), new Animal()];
print(h.shape.area());
print(h.pets.length);

// Expected output:
// 5
// 4
// 2

// MYT-752 (1): the bound of T is not T: it may be bound to a subclass.
class Animal { public constructor() { } }
class Dog extends Animal { public constructor() : super() { } }
class Box<T> {
    public T item;

    public constructor(T item) { this.item = item; }
}

function <T extends Animal> wrap(T item): Box<T> { return new Box<Animal>(item); }

print(wrap<Dog>(new Dog()).item != null);

// MYT-547: getClass() answers the runtime class whatever the receiver's
// static type: an interface, a type parameter, a superclass, Object; inside
// a class through `this` and `super` (Java: super.getClass() is this
// object's class); and through `?.`, which gives null for a null receiver.
import * from "../../lib/reflect/Class.mt";
import * from "../../lib/primitives/Int.mt";

interface Shape {
    function area(): int;
}

class Square implements Shape {
    public int side;

    public constructor(int side) {
        this.side = side;
    }

    public function area(): int {
        return this.side * this.side;
    }
}

class Animal {
    public constructor() {
    }
}

class Dog extends Animal {
    public constructor() : super() {
    }

    public function viaThis(): string {
        return this.getClass().getName();
    }

    public function viaSuper(): string {
        return super.getClass().getName();
    }
}

class Holder<T> {
    public T item;

    public constructor(T item) {
        this.item = item;
    }

    public function itemClass(): string {
        return this.item.getClass().getName();
    }
}

Shape shape = new Square(2);
print("interface-typed: " + shape.getClass().getName());
Animal animal = new Dog();
print("superclass-typed: " + animal.getClass().getName());
Object anything = new Dog();
print("Object-typed: " + anything.getClass().getName());
Dog dog = new Dog();
print("this: " + dog.viaThis() + ", super: " + dog.viaSuper());
Holder<Int> holder = new Holder<Int>(new Int(3));
print("type parameter: " + holder.itemClass() + ", holder: " + holder.getClass().getName());
Dog? none = null;
Class? missing = none?.getClass();
print("?. on null: " + (missing == null));
Dog? some = new Dog();
Class? present = some?.getClass();
print("?. on a Dog: " + (present != null));

// Expected output:
// interface-typed: Square
// superclass-typed: Dog
// Object-typed: Dog
// this: Dog, super: Dog
// type parameter: Int, holder: Holder<Int>
// ?. on null: true
// ?. on a Dog: true

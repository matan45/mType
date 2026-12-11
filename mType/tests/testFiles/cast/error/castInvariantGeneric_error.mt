// Error: generic classes are invariant, so a Container<Dog> is not a
// Container<Animal>; allowing the cast would let an Animal be stored in a
// container of dogs. (MYT-611: this fixture used the unsupported `as`
// operator and failed at parse time.)
class Animal {
    public constructor() {}
    public function getType(): string { return "Animal"; }
}

class Dog extends Animal {
    public constructor() {}
    public function getType(): string { return "Dog"; }
}

class Container<T> {
    public T item;
    public constructor(T item) { this.item = item; }
    public function setItem(T newItem): void { this.item = newItem; }
    public function getItem(): T { return this.item; }
}

Container<Dog> dogContainer = new Container<Dog>(new Dog());
Object o = dogContainer;
Container<Animal> animalContainer = (Container<Animal>) o;  // Error
animalContainer.setItem(new Animal());
print("This should not execute");

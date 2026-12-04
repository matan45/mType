// Error: a Container<Animal> is not a Container<Dog>: nothing guarantees the
// container holds a Dog. (MYT-611: this fixture used the unsupported `as`
// operator and failed at parse time.)
class Animal {
    public constructor() {}
    public function makeSound(): string { return "Animal sound"; }
}

class Dog extends Animal {
    public constructor() {}
    public function makeSound(): string { return "Bark"; }
}

class Container<T extends Animal> {
    public T item;
    public constructor(T item) { this.item = item; }
    public function getItem(): T { return this.item; }
}

Container<Animal> animalContainer = new Container<Animal>(new Animal());
Object o = animalContainer;
Container<Dog> dogContainer = (Container<Dog>) o;  // Error
print(dogContainer.getItem().makeSound());
print("This should not execute");

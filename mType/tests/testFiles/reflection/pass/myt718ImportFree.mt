// MYT-718: getClass() needs no import. The compiler finds lib/reflect itself:
// bare and chained, typed, ?., super, interpolated, in a lambda and a field
// initializer, on arrays and primitives.
class Animal {
    public constructor() {}
    public function kind(): string { return this.getClass().getName(); }
}

class Dog extends Animal {
    public string tag = this.getClass().getName() + "-tag";
    public constructor(): super() {}
    public function superKind(): string { return super.getClass().getName(); }
}

interface Naming {
    function of(Animal a): string;
}

Dog dog = new Dog();
Animal? none = null;
Class typed = dog.getClass();
Naming naming = a -> a.getClass().getName();
int[] numbers = [1, 2];

print(dog.getClass());
print(dog.getClass().getName());
print(typed.getSuperclass()?.getName());
print(dog.kind() + " " + dog.superKind() + " " + dog.tag);
print(none?.getClass() == null);
print($"interpolated {dog.getClass().getName()}");
print(naming.of(dog));
print(numbers.getClass().getName());
print(5.getClass().getName() + " " + "x".getClass().getName() + " " + true.getClass().getName());
print(dog.getClass() == typed);

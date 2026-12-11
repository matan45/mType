// MYT-600: isAssignableFrom with array mirrors: Object accepts any array, an
// array accepts itself, and arrays are invariant (Animal[] does not accept
// Dog[]), matching the runtime isClassOf for arrays.

import * from "../../lib/reflect/Class.mt";

class Animal {
    public constructor() {}
}

class Dog extends Animal {
    public constructor() : super() {}
}

Class object = Class::forName("Object");
Class animals = Class::forName("Animal[]");
Class dogs = Class::forName("Dog[]");
Class animal = Class::forName("Animal");
print(object.isAssignableFrom(animals));
print(animals.isAssignableFrom(animals));
print(animals.isAssignableFrom(dogs));
print(animals.isAssignableFrom(object));
print(animal.isAssignableFrom(animals));

// Expected output:
// true
// true
// false
// false
// false

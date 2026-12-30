// MYT-544: arrays of every element kind — primitive, class, interface — are
// Class mirrors; assignability matches isClassOf: invariant arrays (an
// Animal[] does not accept a Dog[], MYT-137), Object accepts every array.
import * from "../../lib/reflect/Class.mt";

class Animal { }
class Dog extends Animal { }
interface Pet { }

Class ints = Class::forName("int[]");
Class dogs = Class::forName("Dog[]");
Class animals = Class::forName("Animal[]");
Class pets = Class::forName("Pet[]");
Class object = Class::forName("Object");

print("arrays: " + ints.isArray() + " " + dogs.isArray() + " " + pets.isArray());
Class? petElement = pets.getComponentType();
if (petElement != null) {
    print("Pet[] element is interface: " + petElement.isInterface());
}
print("Animal[] from Dog[]: " + animals.isAssignableFrom(dogs));
print("Dog[] from Dog[]: " + dogs.isAssignableFrom(Class::forName("Dog[]")));
print("Object from Pet[]: " + object.isAssignableFrom(pets));
print("Object from int[]: " + object.isAssignableFrom(ints));
print("int[] from Object: " + ints.isAssignableFrom(object));

Dog[] pack = new Dog[2];
print("Dog[] isInstance: " + dogs.isInstance(pack));
print("Animal[] isInstance: " + animals.isInstance(pack));

// Expected output:
// arrays: true true true
// Pet[] element is interface: true
// Animal[] from Dog[]: false
// Dog[] from Dog[]: true
// Object from Pet[]: true
// Object from int[]: true
// int[] from Object: false
// Dog[] isInstance: true
// Animal[] isInstance: false

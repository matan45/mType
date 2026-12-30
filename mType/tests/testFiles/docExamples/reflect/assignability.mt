import * from "../../lib/reflect/Class.mt";
import * from "../../lib/primitives/Int.mt";

interface Animal { }

class Dog implements Animal { }

class Puppy extends Dog { }

Class animal = Class::forName("Animal");
Class dog = Class::forName("Dog");
print(animal.isAssignableFrom(Class::forName("Puppy")));               // true: through Dog
print(dog.isAssignableFrom(animal));                                   // false
print(dog.isInstance(new Puppy()));                                    // true
print(Class::forName("Dog[]").isAssignableFrom(Class::forName("Puppy[]")));  // false: arrays are invariant
Class? boxed = Class::forName("int").getBoxedType();                    // null for a non-primitive
if (boxed != null) {
    print(boxed.getName());                                            // Int
}

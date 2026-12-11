// Error (MYT-611): generic classes are invariant, and a class-target cast now
// checks type arguments: a HashMap<Int, Dog> is not a HashMap<Int, Animal>.
// This cast used to succeed because casts ignored type arguments.
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/collections/HashMap.mt";

class Animal {
    public function speak(): void { print("Animal"); }
}

class Dog extends Animal {
    public function speak(): void { print("Woof"); }
}

HashMap<Int, Dog> dogs = new HashMap<Int, Dog>();
dogs.put(new Int(1), new Dog());

Object o = dogs;
HashMap<Int, Animal> animals = (HashMap<Int, Animal>) o;
print("unreachable");

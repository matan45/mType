// Error (MYT-611): generic classes are invariant, and a class-target cast now
// checks type arguments: an ArrayList<Dog> is not an ArrayList<Animal>. This
// cast used to succeed because casts ignored type arguments.
import * from "../../lib/collections/ArrayList.mt";

class Animal {
    public function speak(): void { print("Animal"); }
}

class Dog extends Animal {
    public function speak(): void { print("Woof"); }
}

ArrayList<Dog> dogs = new ArrayList<Dog>();
dogs.add(new Dog());
dogs.add(new Dog());

Object o = dogs;
ArrayList<Animal> animals = (ArrayList<Animal>) o;
print("unreachable");

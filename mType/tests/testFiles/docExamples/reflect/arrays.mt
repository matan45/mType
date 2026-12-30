import * from "../../lib/reflect/Array.mt";
import * from "../../lib/primitives/Int.mt";

class Animal {
    public string name;

    public constructor(string name) {
        this.name = name;
    }
}

class Dog extends Animal {
    public constructor(string name) : super(name) { }
}

Class animal = Class::forName("Animal");
Object herd = Array::newInstance(animal, 3);
print(herd.getClass().getName());                                   // Animal[]
print(herd.getClass() == Class::forName(animal.getName() + "[]"));  // true
Array::set(herd, 0, new Dog("rex"));                                // a subclass fits
Animal[] typed = (Animal[]) herd;
print(typed[0].name + " " + Array::getLength(herd));                // rex 3
Object counts = Array::newInstance(Class::forName("int"), 2);
Array::set(counts, 1, new Int(41));                                 // unboxed into the int[]
print(Array::get(counts, 1));                                       // 41
try {
    Array::set(counts, 2, new Int(1));
} catch (IndexOutOfBoundsException e) {
    print(e.getMessage());   // Array index out of bounds: 2 for array of size 2
}

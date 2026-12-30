// MYT-752: what the argument says stands: the elements are Dogs.
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/functional/Function.mt";
import * from "../../lib/collections/ArrayList.mt";
import * from "../../lib/interfaces/List.mt";

class Animal {
    public int age;
    public constructor(int age) { this.age = age; }
    public function name(): string { return "animal" + this.age; }
}
class Dog extends Animal {
    public constructor(int age) : super(age) { }
    @Override public function name(): string { return "dog" + this.age; }
}
class Cat extends Animal {
    public constructor(int age) : super(age) { }
    @Override public function name(): string { return "cat" + this.age; }
}

interface Lister { function <T> listOf(T item): List<T>; }
class Lists implements Lister {
    public constructor() { }
    public function <T> listOf(T item): List<T> { List<T> result = new ArrayList<T>(); result.add(item); return result; }
}
Lister lister = new Lists();
for (Cat cat : lister.listOf(new Dog(1))) { print(cat.name()); }

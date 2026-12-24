// MYT-741: sorted() takes elements that inherit compareTo from a class that
// is comparable to itself: a Dog is a Comparable<Animal>, not a Comparable<Dog>.
import * from "../../lib/interfaces/Comparable.mt";
import * from "../../lib/collections/ArrayList.mt";

class Animal implements Comparable<Animal> {
    public int age;
    public constructor(int age) { this.age = age; }
    public function compareTo(Animal other): int { return this.age - other.age; }
}
class Dog extends Animal { public constructor(int age) : super(age) { } }

ArrayList<Dog> dogs = new ArrayList<Dog>();
for (int age : [7, 3, 5]) { dogs.add(new Dog(age)); }
dogs.stream().sorted().forEach(dog -> print(dog.age));

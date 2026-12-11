// MYT-576: Comparators::comparing builds a comparator from a key function; the
// key's natural order decides.
import * from "../../lib/collections/ArrayList.mt";
import * from "../../lib/functional/Comparators.mt";
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/String.mt";

class Person {
    public string name;
    public int age;
    constructor(string name, int age) { this.name = name; this.age = age; }
    public function toString(): string { return this.name + "(" + this.age + ")"; }
}

ArrayList<Person> people = new ArrayList<Person>();
people.add(new Person("Cleo", 31));
people.add(new Person("Avi", 45));
people.add(new Person("Bea", 22));
people.sort(Comparators::comparing<Person, Int>(p -> new Int(p.age)));
print("by age: " + people.toString());
people.sort(Comparators::comparing<Person, String>(p -> new String(p.name)));
print("by name: " + people.toString());

// Expected output:
// by age: [Bea(22), Cleo(31), Avi(45)]
// by name: [Avi(45), Bea(22), Cleo(31)]

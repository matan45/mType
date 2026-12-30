// MYT-43: a bound that names the type parameter: an Employee is a Comparable<Person>, no Comparable<Employee>.
import * from "../../lib/interfaces/Comparable.mt";
class Person implements Comparable<Person> {
    public constructor() { }
    @Override
    public function compareTo(Person other): int { return 0; }
}
class Employee extends Person { public constructor() : super() { } }
function <T extends Comparable<T>> larger(T a, T b): T { return a.compareTo(b) > 0 ? a : b; }
Employee larger = larger<Employee>(new Employee(), new Employee());

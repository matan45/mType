// MYT-43: a bound that names the type parameter itself.
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/String.mt";
class Animal { public constructor() { } }
class Dog extends Animal { public constructor() : super() { } }
import * from "../../lib/interfaces/Comparable.mt";
function <T extends Comparable<T>> larger(T a, T b): T { return a.compareTo(b) > 0 ? a : b; }
print(larger(new Dog(), new Dog()) isClassOf Dog);

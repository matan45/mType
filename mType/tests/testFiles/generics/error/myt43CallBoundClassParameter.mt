// MYT-43: a bound that names the type parameter of the class: it is what the receiver gives it.
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/String.mt";
class Animal { public constructor() { } }
class Dog extends Animal { public constructor() : super() { } }
class Kennel<A> { public constructor() { } public function <D extends A> add(D one): int { return 1; } }
print(new Kennel<Animal>().add(new Dog()));
print(new Kennel<Animal>().add(new String("a")));

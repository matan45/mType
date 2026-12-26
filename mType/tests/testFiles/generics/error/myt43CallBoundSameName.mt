// MYT-43: the caller has a T too. The message names the T of `add`, which the
// compiler keeps apart from it.
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/String.mt";
class Animal { public constructor() { } }
class Dog extends Animal { public constructor() : super() { } }
class Kennel<A> { public constructor() { } public function <T extends Animal> add(T one): int { return 1; } }
function <T> fill(Kennel<T> kennel, String text): int { return kennel.add(text); }
print(fill(new Kennel<Int>(), new String("a")));

import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/Float.mt";
import * from "../../lib/primitives/Bool.mt";
import * from "../../lib/primitives/String.mt";
import * from "../../lib/functional/Function.mt";
// MYT-752: the `int` cannot hold a Dog.

interface Service { function <A, B> convert(A item, Function<A, B> how): B; }
class Converts implements Service {
    public constructor() { }
    public function <A, B> convert(A item, Function<A, B> how): B { return how.apply(item); }
}
Service service = new Converts();
class Dog { public constructor() { } }

int count = service.convert(new Dog(), x -> x);
print(count);

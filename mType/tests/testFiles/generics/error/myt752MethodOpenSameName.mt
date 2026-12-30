// MYT-752: the same for a T that nothing says.
import * from "../../lib/primitives/Int.mt";
class Box<T> { public T? item; public constructor(T? item) { this.item = item; } }
class Kennel<A> { public constructor() { } public function <T> none(): Box<T> { return new Box<T>(null); } }
function <T> fill(Kennel<T> kennel): bool { return kennel.none().item == null; }
print(fill(new Kennel<Int>()));

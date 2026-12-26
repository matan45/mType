// MYT-43: a method called on an interface, with a written type argument.
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/String.mt";
class Animal { public constructor() { } }
class Dog extends Animal { public constructor() : super() { } }
interface Keeper { function <T extends Animal> count(): int; }
class PlainKeeper implements Keeper { public constructor() { } public function <T extends Animal> count(): int { return 1; } }
Keeper keeper = new PlainKeeper();
print(keeper.count<String>());

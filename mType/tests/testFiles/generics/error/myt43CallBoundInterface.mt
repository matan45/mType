// MYT-43: a method called on an interface.
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/String.mt";
class Animal { public constructor() { } }
class Dog extends Animal { public constructor() : super() { } }
interface Keeper { function <T extends Animal> keep(T one): T; }
class PlainKeeper implements Keeper { public constructor() { } public function <T extends Animal> keep(T one): T { return one; } }
Keeper keeper = new PlainKeeper();
print(keeper.keep(new String("a")));

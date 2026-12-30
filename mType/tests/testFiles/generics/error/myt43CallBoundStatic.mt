// MYT-43: a static method.
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/String.mt";
class Animal { public constructor() { } }
class Dog extends Animal { public constructor() : super() { } }
class Keeper { public constructor() { } public static function <T extends Animal> keep(T one): T { return one; } }
print(Keeper::keep(new String("a")));

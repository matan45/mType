// MYT-43: a method of a class, with a written type argument.
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/String.mt";
class Animal { public constructor() { } }
class Dog extends Animal { public constructor() : super() { } }
class Keeper { public constructor() { } public function <T extends Animal> count(): int { return 1; } }
print(new Keeper().count<String>());

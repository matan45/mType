// MYT-43: a primitive is reported with its box.
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/String.mt";
class Animal { public constructor() { } }
class Dog extends Animal { public constructor() : super() { } }
function <T extends Animal> keep(T one): T { return one; }
print(keep(5));

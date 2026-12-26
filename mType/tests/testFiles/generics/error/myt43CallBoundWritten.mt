// MYT-43: a written type argument that does not satisfy the bound.
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/String.mt";
class Animal { public constructor() { } }
class Dog extends Animal { public constructor() : super() { } }
function <T extends Animal> count(int n): int { return n; }
print(count<String>(1));

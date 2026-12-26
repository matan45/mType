// MYT-43: a type parameter of the caller without a bound may be any type.
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/String.mt";
class Animal { public constructor() { } }
class Dog extends Animal { public constructor() : super() { } }
function <T extends Animal> keep(T one): T { return one; }
function <U> passOn(U one): U { return keep(one); }
print(passOn(new Dog()) isClassOf Dog);

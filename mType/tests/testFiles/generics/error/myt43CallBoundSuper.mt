// MYT-43: a method called with super.
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/String.mt";
class Animal { public constructor() { } }
class Dog extends Animal { public constructor() : super() { } }
class Keeper { public constructor() { } public function <T extends Animal> keep(T one): T { return one; } }
class TextKeeper extends Keeper {
    public constructor() : super() { }
    public function text(): String { return super.keep(new String("a")); }
}
print(new TextKeeper().text());

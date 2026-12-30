// MYT-718: a function imported under an alias never names an inherited method:
// `triple` stands for the function `thrice`, not for Base.thrice. A method
// named like the alias itself wins, inherited or own, as over any function.
import { twice as dbl, thrice as triple } from "shapes.mt";

class Base {
    public constructor() { }
    public function thrice(int x): int { return -1; }
    public function dbl(int x): int { return x + 1; }
}

class Child extends Base {
    public constructor() : super() { }
    public function byAlias(int x): int { return triple(x); }
    public function byName(int x): int { return thrice(x); }
    public function inherited(int x): int { return dbl(x); }
    public static function inStatic(int x): int { return dbl(x) + triple(x); }
}

Child c = new Child();
print(c.byAlias(4));
print(c.byName(4));
print(c.inherited(4));
print(Child::inStatic(4));

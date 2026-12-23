// A primitive argument is boxed for an Int? parameter as it is for an Int one:
// in an overloaded method, and in a method called through a subclass.
import * from "../../lib/primitives/Int.mt";

class Base {
    constructor() { }

    public function one(Int? p): float { return 1.5; }

    public function two(Int? p): float { return 2.5; }
    public function two(string p): string { return p; }
}
class Sub extends Base {
    public int n;
    constructor() : super() { this.n = 2; }
}

Sub s = new Sub();
print(s.one(s.n) - s.n);
print(s.two(3) - s.n);
print(s.two("text"));

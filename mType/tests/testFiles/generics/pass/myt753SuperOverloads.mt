// MYT-753: the same for a method of the parent called with super.
import { Int } from "../../lib/primitives/Int.mt";
class P {
    public constructor() { }
    public function <R> id(R x): R { return x; }
    public function <R> id(R x, R y): R { return y; }
}
class K extends P {
    public constructor() : super() { }
    public function go(Int x): Int { return super.id(x); }
    public function go(Int x, Int y): Int { return super.id(x, y); }
}
print(new K().go(new Int(3)) + " " + new K().go(new Int(3), new Int(4)));

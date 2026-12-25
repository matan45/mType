// MYT-753: super.id(x) on a generic method needs its type arguments, as this.id(x) does.
import { Int } from "../../lib/primitives/Int.mt";
class P {
    public constructor() { }
    public function <R> id(R x): R { return x; }
}
class K extends P {
    public constructor() : super() { }
    public function go(Int x): Int { return super.id(x); }
}
print(new K().go(new Int(3)));

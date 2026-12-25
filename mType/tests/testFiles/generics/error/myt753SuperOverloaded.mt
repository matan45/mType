// MYT-753: with several methods of the name, the call has to say it.
import { Int } from "../../lib/primitives/Int.mt";
class P {
    public constructor() { }
    public function <R> id(R x): R { return x; }
    public function <R> id(R x, R y): R { return y; }
}
class K extends P {
    public constructor() : super() { }
    public function go(Int x): Int { return super.id(x); }
}
print(new K().go(new Int(3)));

// MYT-753: super.two takes two type arguments.
import { Int } from "../../lib/primitives/Int.mt";
class P {
    public constructor() { }
    public function <A, B> two(A a, B b): string { return "" + a + b; }
}
class K extends P {
    public constructor() : super() { }
    public function go(): string { return super.two<Int>(new Int(1), new Int(2)); }
}
print(new K().go());

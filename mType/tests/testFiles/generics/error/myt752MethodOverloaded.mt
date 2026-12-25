// MYT-752: with several methods of the name, the call has to say it.
import * from "../../lib/primitives/Int.mt";
class Maker {
    public constructor() { }
    public function <T> same(T one): T { return one; }
    public function <T> same(T one, T other): T { return other; }
}
print(new Maker().same(new Int(1)).getValue());

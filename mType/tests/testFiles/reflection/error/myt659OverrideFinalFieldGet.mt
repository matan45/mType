// MYT-659 AC2: Field.get is final (the compiler calls its native directly),
// so a subclass cannot override it.
import * from "../../lib/reflect/Class.mt";

class MyField extends Field {
    public constructor() : super(0, 0, "fake") { }

    public function get(Object? instance): Object {
        return this;
    }
}

print("FAIL: compiled");

// MYT-659 AC2: Method.invoke is final (the compiler calls its native
// directly), so a subclass cannot override it. MYT-751: there is no subclass
// either, since the constructors of Method are private.
import * from "../../lib/reflect/Class.mt";

class MyMethod extends Method {
    public constructor() : super(0, 0, "fake") { }

    public function invoke(Object? instance, Object[] args): Object {
        return this;
    }
}

print("FAIL: compiled");

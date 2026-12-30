// MYT-561 error: a handler returning null from a method whose return type (int) is not
// nullable.
import * from "../../lib/reflect/Proxy.mt";
import * from "../../lib/primitives/Int.mt";

@Proxyable
interface Tally {
    function count(): int;
}

class Nothing implements InvocationHandler {
    public function invoke(Object proxy, Method method, Object[] args): Object? {
        return null;
    }
}

Tally t = (Tally) Proxy::newProxyInstance(Class::forName("Tally"), new Nothing());
print(t.count());

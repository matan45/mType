// MYT-561 error: a sub-interface that declares again a method of the interface it
// extends: the proxy finds each Method by name and parameter count, so two
// methods "find/1" are outside version 1.
import * from "../../lib/reflect/Proxy.mt";
import * from "../../lib/primitives/Int.mt";

interface Base {
    function find(int id): string;
}

@Proxyable
interface Lookup extends Base {
    function find(int id): string;
}

class Silent implements InvocationHandler {
    public function invoke(Object proxy, Method method, Object[] args): Object? {
        return null;
    }
}

Object p = Proxy::newProxyInstance(Class::forName("Lookup"), new Silent());
print("unreachable");

// MYT-561 error: a generic interface is outside version 1 (no proxy class).
import * from "../../lib/reflect/Proxy.mt";
import * from "../../lib/primitives/Int.mt";

@Proxyable
interface Repo<T> {
    function get(int id): T;
}

class Silent implements InvocationHandler {
    public function invoke(Object proxy, Method method, Object[] args): Object? {
        return null;
    }
}

Object p = Proxy::newProxyInstance(Class::forName("Repo"), new Silent());
print("unreachable");

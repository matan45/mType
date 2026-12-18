// MYT-561 error: an interface with an async method is outside version 1.
import * from "../../lib/reflect/Proxy.mt";
import * from "../../lib/primitives/Int.mt";

@Proxyable
interface Loader {
    function async load(int id): Promise<Int>;
}

class Silent implements InvocationHandler {
    public function invoke(Object proxy, Method method, Object[] args): Object? {
        return null;
    }
}

Object p = Proxy::newProxyInstance(Class::forName("Loader"), new Silent());
print("unreachable");

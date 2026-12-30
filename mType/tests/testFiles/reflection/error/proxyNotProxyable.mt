// MYT-561 error: an interface without @Proxyable has no proxy class.
import * from "../../lib/reflect/Proxy.mt";
import * from "../../lib/primitives/Int.mt";

interface Plain {
    function run(): void;
}

class Silent implements InvocationHandler {
    public function invoke(Object proxy, Method method, Object[] args): Object? {
        return null;
    }
}

Object p = Proxy::newProxyInstance(Class::forName("Plain"), new Silent());
print("unreachable");

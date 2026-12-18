// MYT-561 error: a class is not an interface.
import * from "../../lib/reflect/Proxy.mt";
import * from "../../lib/primitives/Int.mt";

class Thing {
    public constructor() { }
}

class Silent implements InvocationHandler {
    public function invoke(Object proxy, Method method, Object[] args): Object? {
        return null;
    }
}

Object p = Proxy::newProxyInstance(Class::forName("Thing"), new Silent());
print("unreachable");

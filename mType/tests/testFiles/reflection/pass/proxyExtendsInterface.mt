// MYT-561: the proxy of an interface forwards the methods it inherits from
// the interfaces it extends; the handler receives each method's declaring
// interface's Method.
import * from "../../lib/reflect/Proxy.mt";
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/Float.mt";
import * from "../../lib/primitives/Bool.mt";
import * from "../../lib/primitives/String.mt";

interface Base {
    function id(): int;
}

@Proxyable
interface Named extends Base {
    function name(): string;
}

class Echo implements InvocationHandler {
    public function invoke(Object proxy, Method method, Object[] args): Object? {
        print(method.getDeclaringClass().getName() + "." + method.getName());
        if (method.getName() == "id") { return new Int(7); }
        return new String("seven");
    }
}

Named n = (Named) Proxy::newProxyInstance(Class::forName("Named"), new Echo());
print(n.name());
print(n.id());
Base b = n;
print(b.id() + 1);

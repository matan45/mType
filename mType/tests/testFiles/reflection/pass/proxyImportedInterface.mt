// MYT-652: a @Proxyable interface declared in an imported file gets its proxy
// class (it had none: "ImpGreeter has no proxy class").
import * from "../../lib/reflect/Proxy.mt";
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/String.mt";
import * from "proxyImported/ImpGreeter.mt";

class Echo implements InvocationHandler {
    public constructor() {}

    public function invoke(Object proxy, Method method, Object[] args): Object? {
        if (method.getName() == "greet") {
            return new String("hi " + (string) args[0]);
        }
        return new Int(7);
    }
}

ImpGreeter g = (ImpGreeter) Proxy::newProxyInstance(Class::forName("ImpGreeter"), new Echo());
print(g.greet("bob"));
print(g.count() + 1);

import * from "../../lib/reflect/Proxy.mt";
import * from "../../lib/primitives/Int.mt";

@Proxyable
interface Calculator {
    function add(int a, int b): int;
    function reset(): void;
}

class Tracing implements InvocationHandler {
    public function invoke(Object proxy, Method method, Object[] args): Object? {
        print("called " + method.getName() + " with " + args.length + " argument(s)");
        if (method.getName() == "add") {
            return new Int((int) args[0] + (int) args[1]);
        }
        return null;                                   // a void method's result is ignored
    }
}

Calculator calc = (Calculator) Proxy::newProxyInstance(Class::forName("Calculator"), new Tracing());
print(calc.add(2, 3));                                 // called add with 2 argument(s), then 5
calc.reset();                                          // called reset with 0 argument(s)
print(calc.getClass().getName());                      // $Proxy$Calculator

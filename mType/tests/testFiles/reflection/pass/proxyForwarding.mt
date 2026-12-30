// MYT-561: a @Proxyable interface gets a generated proxy class. Every call on
// the proxy reaches the InvocationHandler with the interface's Method (the
// same mirror Class.getMethod returns) and the arguments; the handler's result
// comes back converted to the method's return type.
import * from "../../lib/reflect/Proxy.mt";
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/Float.mt";
import * from "../../lib/primitives/Bool.mt";
import * from "../../lib/primitives/String.mt";

@Proxyable
interface Greeter {
    function greet(string name): string;
    function count(): int;
    function reset(): void;
    function flag(bool b, int n): bool;
    function ratio(float x): float;
    function next(): Greeter?;
}

class Recorder implements InvocationHandler {
    public int calls;
    public Method? last;

    public constructor() {
        this.calls = 0;
        this.last = null;
    }

    public function invoke(Object proxy, Method method, Object[] args): Object? {
        this.calls = this.calls + 1;
        this.last = method;
        string n = method.getName();
        print("call " + n + " args=" + args.length);
        if (n == "greet") { return new String("hi " + (string) args[0]); }
        if (n == "count") { return new Int(42); }
        if (n == "flag") { return new Bool((bool) args[0] && (int) args[1] > 1); }
        if (n == "ratio") { return new Float((float) args[0] * 2.0); }
        if (n == "next") { return null; }
        return null;
    }
}

Recorder rec = new Recorder();
Greeter g = (Greeter) Proxy::newProxyInstance(Class::forName("Greeter"), rec);
print(g.greet("bob"));
Method greet = Class::forName("Greeter").getMethod("greet", 1);
print(rec.last == greet);
print(g.count() + 1);
g.reset();
print(g.flag(true, 3));
print(g.ratio(1.25));
Greeter? after = g.next();
print(after == null);
print(rec.calls);
Object asObject = g;
print(asObject isClassOf Greeter);
print(g.getClass().getName());

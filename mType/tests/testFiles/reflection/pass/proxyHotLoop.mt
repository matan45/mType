// MYT-561: proxies in hot loops, run with and without the JIT and from .mtc:
// a call site that only sees a proxy, a site warmed on a real class and then
// given a proxy, a site alternating between the two, string concatenation of
// a proxied result, Method.invoke on a proxy, and a handler that throws on
// every 1000th call, caught inside the loop.
import * from "../../lib/reflect/Proxy.mt";
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/Float.mt";
import * from "../../lib/primitives/Bool.mt";
import * from "../../lib/primitives/String.mt";
import * from "../../lib/exceptions/IllegalStateException.mt";

@Proxyable
interface Counter {
    function add(int x): int;
    function label(): string;
}

class Real implements Counter {
    private int total;

    public constructor() {
        this.total = 0;
    }

    public function add(int x): int {
        this.total = this.total + x;
        return this.total;
    }

    public function label(): string {
        return "real";
    }
}

class Summing implements InvocationHandler {
    public int total;
    public int calls;

    public constructor() {
        this.total = 0;
        this.calls = 0;
    }

    public function invoke(Object proxy, Method method, Object[] args): Object? {
        this.calls = this.calls + 1;
        if (method.getName() == "label") { return new String("proxy"); }
        int x = (int) args[0];
        if (x % 1000 == 999) {
            throw new IllegalStateException("every 1000th");
        }
        this.total = this.total + x;
        return new Int(this.total);
    }
}

class Driver {
    public static function only(Counter c, int n): int {
        int last = 0;
        int failures = 0;
        for (int i = 0; i < n; i = i + 1) {
            try {
                last = c.add(i);
            } catch (IllegalStateException e) {
                failures = failures + 1;
            }
        }
        return last + failures;
    }

    public static function mixed(Counter a, Counter b, int n): int {
        int sum = 0;
        for (int i = 0; i < n; i = i + 1) {
            if (i % 2 == 0) {
                sum = sum + a.add(1);
            } else {
                sum = sum + b.add(1);
            }
        }
        return sum;
    }

    public static function labels(Counter c, int n): string {
        string s = "";
        for (int i = 0; i < n; i = i + 1) {
            if (i % 5000 == 0) {
                s = s + c.label() + ";";
            }
        }
        return s;
    }

    public static function reflective(Method m, Counter c, int n): int {
        int last = 0;
        Object[] args = new Object[1];
        args[0] = new Int(2);
        for (int i = 0; i < n; i = i + 1) {
            last = (int) m.invoke(c, args);
        }
        return last;
    }
}

int N = 20000;
Class counter = Class::forName("Counter");
Summing first = new Summing();
print("only " + Driver::only((Counter) Proxy::newProxyInstance(counter, first), N));
print("warm " + Driver::only(new Real(), N));
Summing second = new Summing();
print("after warm " + Driver::only((Counter) Proxy::newProxyInstance(counter, second), N));
print("mixed " + Driver::mixed(new Real(), (Counter) Proxy::newProxyInstance(counter, new Summing()), N));
print("labels " + Driver::labels((Counter) Proxy::newProxyInstance(counter, new Summing()), N));
print("reflective " + Driver::reflective(counter.getMethod("add", 1), (Counter) Proxy::newProxyInstance(counter, new Summing()), N));
print("calls " + first.calls + " " + second.calls);

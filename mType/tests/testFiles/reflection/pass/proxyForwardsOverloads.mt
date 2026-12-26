import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/String.mt";
import * from "../../lib/reflect/Class.mt";
import * from "../../lib/reflect/Method.mt";
import * from "../../lib/reflect/Proxy.mt";

// MYT-750: a proxy that passes the call on with Method.invoke runs what the
// call on the object itself does.
class Apple { public constructor() { } }
class RedApple extends Apple { public constructor() : super() { } }
class Box<T> { }

@Proxyable
interface Service {
    function put(Apple x): string;
    function put(Apple x, int n): int;
    function name(): string;
    function none(): void;
    function size(int[] numbers, Object? other): Int?;
}
class Real implements Service {
    public constructor() { }
    public function put(string x): string { return "string"; }
    public function put(int x): string { return "int"; }
    public function put(Apple x): string { return "Apple"; }
    public function put(string x, int n): int { return -1; }
    public function put(Apple x, int n): int { return n + 1; }
    public function name(): string { return "real"; }
    public function none(): void { print("none"); }
    public function size(int[] numbers, Object? other): Int? { return other == null ? null : new Int(numbers.length); }
}
class RealKid extends Real {
    public constructor() : super() { }
    @Override public function put(string x): string { return "kid's string"; }
    @Override public function put(Apple x): string { return "kid's " + super.put(x); }
}
class Forward implements InvocationHandler {
    private Service target;
    public constructor(Service target) { this.target = target; }
    public function invoke(Object proxy, Method method, Object?[] args): Object? {
        return method.invoke(this.target, args);
    }
}
function proxyOf(Service target): Service {
    return (Service) Proxy::newProxyInstance(Class::forName("Service"), new Forward(target));
}

Service proxy = proxyOf(new RealKid());
print(proxy.put(new RedApple()));
print(proxy.put(new RedApple(), 4));
print(proxy.name());
proxy.none();
print(proxy.size([1, 2], null) == null);
print(proxy.size([1, 2], new Apple()));

Service twice = proxyOf(proxy);
int total = 0;
for (int i = 0; i < 300; i++) {
    total += twice.put(new Apple(), i);
    if (twice.put(new Apple()) == "kid's Apple") { total++; }
}
print(total);

function <T extends Service> through(T service): string {
    return service.put(new RedApple()) + service.put(new Apple(), 1);
}
print(through(proxy));
print(through(new RealKid()));

// A generic interface, by itself and with its type argument.
interface Sink<T> {
    function put(T x): string;
    function box(Box<T> x): string;
    function array(T[] x): string;
    function <U> both(U u, T t): string;
}
class Drain implements Sink<Apple> {
    public constructor() { }
    public function put(int x): string { return "int"; }
    public function put(string x): string { return "string"; }
    public function put(Apple x): string { return "Apple"; }
    public function box(int x): string { return "int"; }
    public function box(Box<Apple> x): string { return "Box<Apple>"; }
    public function array(int x): string { return "int"; }
    public function array(Apple[] x): string { return "Apple[]"; }
    public function <U> both(U u, int t): string { return "int"; }
    public function <U> both(U u, Apple t): string { return "U, Apple"; }
}
for (string name : ["Sink", "Sink<Apple>"]) {
    Class sink = Class::forName(name);
    print(name + ": " + sink.getMethod("put", 1).invoke(new Drain(), [new Apple()]) +
          "; " + sink.getMethod("box", 1).invoke(new Drain(), [new Box<Apple>()]) +
          "; " + sink.getMethod("array", 1).invoke(new Drain(), [[new Apple()]]) +
          "; " + sink.getMethod("both", 2).invoke(new Drain(), [new Apple(), new Apple()]));
}

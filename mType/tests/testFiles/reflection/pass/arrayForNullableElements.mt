import * from "../../lib/primitives/Float.mt";
import * from "../../lib/reflect/Class.mt";
import * from "../../lib/reflect/Method.mt";
import * from "../../lib/reflect/Proxy.mt";

// An array for a parameter `Part?[]`, given to Method.invoke, newInstance and
// a proxy: an array carries the type `Part`, without the `?` of its elements.
class Part { public constructor() { } }

@Proxyable
interface Counter { function count(Part?[] parts, float factor): string; }
class Shop implements Counter {
    public string made;
    public constructor(Part?[] parts) { this.made = "shop of " + parts.length; }
    public function count(Part?[] parts, float factor): string { return "count " + (parts.length + factor); }
    public static function all(Part?[] parts, float factor): string { return "all " + (parts.length + factor); }
}
class Forward implements InvocationHandler {
    private Counter target;
    public constructor(Counter target) { this.target = target; }
    public function invoke(Object proxy, Method method, Object?[] args): Object? {
        return method.invoke(this.target, args);
    }
}

Part?[] parts = new Part?[2];
Part[] full = [new Part()];
Shop shop = new Shop(parts);
for (string name : ["count", "all"]) {
    for (Method method : Class::forName("Shop").getDeclaredMethods()) {
        if (method.getName() == name) {
            print(method.invoke(shop, [parts, new Float(1.5)]));
            print(method.invoke(shop, [full, new Float(1.5)]));
        }
    }
}
Shop made = (Shop) Class::forName("Shop").getConstructors()[0].newInstance([parts]);
print(made.made);
Counter proxy = (Counter) Proxy::newProxyInstance(Class::forName("Counter"), new Forward(shop));
print(proxy.count(parts, 1.5) + ", " + proxy.count(full, 2));

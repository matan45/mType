// MYT-561: the class ProxySynthesisPass generates for Shape behaves exactly
// like ShapeProxyHand, written here by hand with the shape the pass emits
// (user code cannot name a class "$Proxy$Shape").
import * from "../../lib/reflect/Proxy.mt";
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/Float.mt";
import * from "../../lib/primitives/Bool.mt";
import * from "../../lib/primitives/String.mt";

@Proxyable
interface Shape {
    function area(): float;
    function name(): string;
    function scale(int k): void;
}

class ShapeProxyHand implements Shape {
    private final InvocationHandler h;
    private final Method[] methods;

    public constructor(InvocationHandler h) {
        this.h = h;
        this.methods = Proxy::_methodsOf(["Shape", "Shape", "Shape"], ["area", "name", "scale"], [0, 0, 1]);
    }

    public function area(): float {
        return (float) Proxy::_checkReturn(this.h.invoke(this, this.methods[0], []), "Shape.area");
    }

    public function name(): string {
        return (string) Proxy::_checkReturn(this.h.invoke(this, this.methods[1], []), "Shape.name");
    }

    public function scale(int k): void {
        this.h.invoke(this, this.methods[2], [new Int(k)]);
    }
}

class Square implements InvocationHandler {
    private float side;

    public constructor(float side) {
        this.side = side;
    }

    public function invoke(Object proxy, Method method, Object[] args): Object? {
        string n = method.getName();
        if (n == "area") { return new Float(this.side * this.side); }
        if (n == "name") { return new String("square " + this.side); }
        int k = (int) args[0];
        this.side = this.side * k;
        return null;
    }
}

class Driver {
    public static function run(Shape s): string {
        s.scale(3);
        return s.name() + " area " + s.area();
    }
}

Shape generated = (Shape) Proxy::newProxyInstance(Class::forName("Shape"), new Square(1.5));
print(Driver::run(generated));
print(Driver::run(new ShapeProxyHand(new Square(1.5))));
print(Class::forName("$Proxy$Shape").getMethods().length == Class::forName("ShapeProxyHand").getMethods().length);

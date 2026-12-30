// MYT-656: MYT-558's member views follow the getGenericSuperclass rule for an
// open generic receiver. Through `Sub2<T> extends Base<Item>` a member of Base
// is declared by Base<Item> (its B is Item); through `Sub3<T> extends Base<T>`
// by the open Base (its B is B).
import * from "../../lib/reflect/Class.mt";

class Item {
    public constructor() {
    }
}

class Base<B> {
    public B base;

    public constructor(B base) {
        this.base = base;
    }

    public function echo(B value): B {
        return value;
    }
}

class Sub2<T> extends Base<Item> {
    public constructor() : super(new Item()) { }
}

class Sub3<T> extends Base<T> {
    public constructor(T base) : super(base) { }
}

function describe(string label, Class owner): void {
    Field base = owner.getField("base");
    Method echo = owner.getMethod("echo", 1);
    print(label + ": base " + base.getType().getName() + " by " + base.getDeclaringClass().getName() +
          ", echo " + echo.getParameterTypes()[0].getName() + " by " + echo.getDeclaringClass().getName());
}

describe("Sub2", Class::forName("Sub2"));
describe("Sub2<Item>", Class::forName("Sub2<Item>"));
describe("Sub3", Class::forName("Sub3"));
describe("Sub3<Item>", Class::forName("Sub3<Item>"));
Class sub2 = Class::forName("Sub2");
print("same as getGenericSuperclass: " + (sub2.getField("base").getDeclaringClass() == sub2.getGenericSuperclass()));

// Expected output:
// Sub2: base Item by Base<Item>, echo Item by Base<Item>
// Sub2<Item>: base Item by Base<Item>, echo Item by Base<Item>
// Sub3: base B by Base, echo B by Base
// Sub3<Item>: base Item by Base<Item>, echo Item by Base<Item>
// same as getGenericSuperclass: true

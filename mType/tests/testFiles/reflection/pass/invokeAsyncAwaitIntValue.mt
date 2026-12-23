// MYT-647: awaiting Method.invoke of an async method gives the method's value
// after one await. An int returned as Promise<Int> takes the inline promise
// form (PROMISE_INT) and an Int object a heap promise; both unwrap.
import * from "../../lib/reflect/Class.mt";
import * from "../../lib/primitives/Int.mt";

class Calc {
    public constructor() { }

    public function async answer(): Promise<Int> {
        return 42;
    }

    public function async boxed(): Promise<Int> {
        return new Int(43);
    }
}

Object[] none = new Object[0];
Calc calc = new Calc();
Class cls = Class::forName("Calc");
Object raw = await cls.getDeclaredMethod("answer", 0).invoke(calc, none);
Int rawInt = (Int) raw;
print("raw int value: " + rawInt.getValue());
Object boxed = await cls.getDeclaredMethod("boxed", 0).invoke(calc, none);
Int boxedInt = (Int) boxed;
print("boxed value: " + boxedInt.getValue());
Int direct = await calc.answer();
print("same as a direct call: " + (direct.getValue() == rawInt.getValue()));

// Expected output:
// raw int value: 42
// boxed value: 43
// same as a direct call: true

// MYT-550: a private method does not dispatch: made accessible and invoked
// on a subclass instance, the base class's own method runs.
import * from "../../lib/reflect/Class.mt";

class Base {
    public constructor() { }

    private function secret(): string {
        return "base secret";
    }

    public function name(): string {
        return "base";
    }
}

class Derived extends Base {
    public constructor() : super() { }

    public function name(): string {
        return "derived";
    }
}

Object[] none = new Object[0];
Method secret = Class::forName("Base").getDeclaredMethod("secret", 0);
secret.setAccessible(true);
print("private on Derived: " + secret.invoke(new Derived(), none));
Method name = Class::forName("Base").getMethod("name", 0);
print("public on Derived: " + name.invoke(new Derived(), none));

// Expected output:
// private on Derived: base secret
// public on Derived: derived

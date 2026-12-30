// MYT-552: errors of the reflective call itself are not wrapped: they are
// raised before the target runs and arrive as themselves.
import * from "../../lib/primitives/String.mt";
import * from "../../lib/reflect/Class.mt";

class Target {
    public constructor() { }

    public function take(int x): int {
        return x;
    }

    private function hidden(): int {
        return 0;
    }
}

abstract class Shape {
    public constructor() { }
}

Object[] none = new Object[0];
Object[] wrong = new Object[1];
wrong[0] = new String("x");
Class cls = Class::forName("Target");
try {
    cls.getMethod("take", 1).invoke(new Target(), wrong);
} catch (InvocationTargetException e) {
    print("FAIL: wrapped " + e.getMessage());
} catch (IllegalArgumentException e) {
    print("IllegalArgumentException: " + e.getMessage());
}
try {
    cls.getMethod("absent", 0);
} catch (InvocationTargetException e) {
    print("FAIL: wrapped " + e.getMessage());
} catch (NoSuchMethodException e) {
    print("NoSuchMethodException: " + e.getMessage());
}
try {
    cls.getDeclaredMethod("hidden", 0).invoke(new Target(), none);
} catch (InvocationTargetException e) {
    print("FAIL: wrapped " + e.getMessage());
} catch (IllegalAccessException e) {
    print("IllegalAccessException: " + e.getMessage());
}
try {
    Object never = Class::forName("Shape").getDeclaredConstructor(0).newInstance(none);
} catch (InvocationTargetException e) {
    print("FAIL: wrapped " + e.getMessage());
} catch (InstantiationException e) {
    print("InstantiationException: " + e.getMessage());
}

// Expected output:
// IllegalArgumentException: Argument 1 of Target.take(int): expected int, got String
// NoSuchMethodException: Method not found: absent
// IllegalAccessException: Cannot invoke non-public method 'hidden' without setting accessible to true
// InstantiationException: Cannot instantiate abstract class: Shape

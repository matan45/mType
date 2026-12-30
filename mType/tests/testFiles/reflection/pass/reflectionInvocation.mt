// Reflection invocation test
// Method.invoke (instance and static, null receiver) and Constructor.newInstance
// (MYT-555: it used to call the raw int-handle invoke natives, now removed).

import * from "../../lib/primitives/Int.mt";
import * from "../../lib/reflect/Class.mt";
import * from "../../lib/reflect/Field.mt";
import * from "../../lib/reflect/Method.mt";
import * from "../../lib/reflect/Constructor.mt";

// Test class with instance methods, static methods, and constructors with args
class Calculator {
    private int value;

    public constructor(int initial) {
        this.value = initial;
    }

    public function getValue(): int {
        return this.value;
    }

    public function add(int x): int {
        this.value = this.value + x;
        return this.value;
    }

    public function multiply(int x): int {
        this.value = this.value * x;
        return this.value;
    }

    public static function staticAdd(int a, int b): int {
        return a + b;
    }

    private function secretReset(): int {
        this.value = 0;
        return this.value;
    }
}

// === Test 1: Constructor invocation with args ===
print("=== Constructor Invocation ===");
Class calcClass = Class::forName("Calculator");
Constructor ctor = calcClass.getConstructor(1);
Object[] ctorArgs = new Object[1];
ctorArgs[0] = new Int(42);
Calculator calc = (Calculator) ctor.newInstance(ctorArgs);
print("Created via reflection, value: " + calc.getValue());

// === Test 2: Instance method invocation ===
print("=== Instance Method Invocation ===");
Method addMethod = calcClass.getMethod("add", 1);
Object[] addArgs = new Object[1];
addArgs[0] = new Int(8);
int result = (int) addMethod.invoke(calc, addArgs);
print("After add(8): " + result);
print("getValue: " + calc.getValue());

// === Test 3: Another instance method ===
Method mulMethod = calcClass.getMethod("multiply", 1);
Object[] mulArgs = new Object[1];
mulArgs[0] = new Int(3);
result = (int) mulMethod.invoke(calc, mulArgs);
print("After multiply(3): " + result);

// === Test 4: Static method invocation ===
print("=== Static Method Invocation ===");
Method staticAdd = calcClass.getMethod("staticAdd", 2);
Object[] staticArgs = new Object[2];
staticArgs[0] = new Int(10);
staticArgs[1] = new Int(20);
result = (int) staticAdd.invoke(null, staticArgs);
print("staticAdd(10, 20): " + result);

// === Test 5: Private method with accessible=true ===
print("=== Private Method Access ===");
Method secretMethod = calcClass.getDeclaredMethod("secretReset", 0);
secretMethod.setAccessible(true);
Object[] emptyArgs = new Object[0];
result = (int) secretMethod.invoke(calc, emptyArgs);
print("After secretReset: " + result);
print("getValue after reset: " + calc.getValue());

// === Test 6: Create another instance via reflection ===
print("=== Second Constructor Invocation ===");
Object[] ctorArgs2 = new Object[1];
ctorArgs2[0] = new Int(100);
Calculator calc2 = (Calculator) ctor.newInstance(ctorArgs2);
print("Second instance value: " + calc2.getValue());

print("All reflection invocation tests passed");

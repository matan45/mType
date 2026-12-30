// MYT-744: `c ? a : b` has one type, whichever branch runs, and each branch is
// checked against what the value is used for.
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/Float.mt";
import * from "../../lib/primitives/Bool.mt";
import * from "../../lib/primitives/String.mt";

interface Shape { function area(): int; }
class Animal {}
class Dog extends Animal implements Shape { public function area(): int { return 1; } }
class Cat extends Animal implements Shape { public function area(): int { return 2; } }
class Car implements Shape { public function area(): int { return 3; } }
interface Op { function run(int a): int; }

function on(): bool { return true; }
function off(): bool { return false; }

// A primitive and its box: the primitive.
int[] row = [10, 20, 30];
Int two = new Int(2);
print(row[off() ? 1 : two]);
int[] sized = new int[off() ? 1 : two];
print(sized.length);
int count = off() ? 1 : two;
count++;
print(count);
if (off() ? true : new Bool(false)) { print("wrong"); } else { print("unboxed bool"); }
string text = off() ? "a" : new String("b");
print(text + "!");
print((off() ? 0.5 : new Float(1.5)) + 1.0);

// Numbers of two kinds: a float.
print((on() ? 1 : 2.5) / 2);
print((on() ? 1 : new Float(2.5)) / 2);
print((on() ? new Int(1) : 2.5) / 2);
print((true ? 1 : 2.5) / 2);

// Null beside a primitive: its box, which may be null.
Int? maybe = on() ? 1 : null;
print(maybe == null);
Int? none = off() ? 1 : null;
print(none == null);
print((maybe != null ? maybe : 0) + 1);

// Two classes: what both are, or what the value is used for.
print((off() ? new Dog() : new Car()).area());
Shape shape = on() ? new Dog() : new Car();
print(shape.area());
Animal[] pets = on() ? [new Dog()] : [new Cat(), new Dog()];
pets[0] = new Cat();
print(pets[0] isClassOf Cat);
Shape[] shapes = [on() ? new Dog() : new Car(), new Cat()];
print(shapes[0].area() + shapes[1].area());
function pick(bool c): Shape { return c ? new Cat() : new Car(); }
print(pick(false).area());

// A lambda in a branch has the interface that is expected of the whole.
Op op = off() ? a -> a + 1 : (a) -> a + 2;
print(op.run(1));
function use(Op o): int { return o.run(5); }
print(use(on() ? a -> a * 2 : a -> a * 3));
Op? noOp = off() ? a -> a : null;
print(noOp == null);

// One in another, and a call whose type arguments are inferred.
int d = 3;
print(d == 1 ? "one" : d == 2 ? "two" : d == 3 ? "three" : "many");
print((d == 1 ? 1 : d == 2 ? 2.5 : 3) / 2);
function <T> same(T value): T { return value; }
print(row[off() ? 0 : same(new Int(1))]);
print(row[same(new Int(0))]);

function hot(int n): int {
    int sum = 0;
    for (int i = 0; i < n; i++) {
        Int boxed = new Int(i % 3);
        sum += row[i % 2 == 0 ? boxed : 1];
        float half = i % 3 == 0 ? 1 : 0.5;
        if (half == 1.0) { sum++; }
    }
    return sum;
}
print(hot(3000));

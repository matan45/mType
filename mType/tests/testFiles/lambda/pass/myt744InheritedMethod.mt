// MYT-744: an interface is functional when it has one method, its own and the
// inherited ones together.
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/Float.mt";
import * from "../../lib/primitives/Bool.mt";
import * from "../../lib/primitives/String.mt";

interface Num { function run(int n): int; }
interface Child extends Num { }
interface Grandchild extends Child { }
Child child = n -> n + 1;
print(child.run(1));
Num seenAsNum = child;
print(seenAsNum.run(2));
Grandchild grandchild = n -> n + 2;
print(grandchild.run(1));

// The type arguments along `extends`, in another order and closed.
interface Fn<A, B> { function apply(A a): B; }
interface Back<X, Y> extends Fn<Y, X> { }
interface Length extends Fn<String, Int> { }
Back<Int, String> back = text -> text.length();
print(back.apply(new String("four")).getValue());
Length length = text -> text.length();
print(length.apply("three").getValue());
function <T> twice(Back<T, T> f, T value): T { return f.apply(f.apply(value)); }
print(twice<Int>(n -> n + 1, new Int(5)).getValue());

// A method declared again counts once, also along two ways up.
interface Again extends Num { function run(int number): int; }
interface Left extends Num { }
interface Right extends Num { }
interface Both extends Left, Right { }
interface Closed extends Fn<Int, Int> { function apply(Int number): Int; }
Again again = n -> n * 10;
print(again.run(2));
Both both = n -> n * 20;
print(both.run(2));
interface MaybeA { function find(String key): Int?; }
interface SureB { function find(String key): Int; }
interface Find extends MaybeA, SureB { }
Closed closed = n -> n + n;
print(closed.apply(new Int(4)).getValue());
Find find = key -> key.length();
SureB sure = find;
print(sure.find("seven").getValue());

// Object's methods do not count, wherever they are declared.
interface Named { function toString(): string; }
interface Shown extends Num, Named { function equals(Object other): bool; }
Shown shown = n -> n - 1;
print(shown.run(1));
print(shown.equals(shown));
print(shown.toString() == "ran");
interface Text extends Named { }
Text text = () -> "ran";
print(text.toString());

// In every place, and as the choice of an overload.
interface Two { function both(int a, int b): int; }
interface TwoChild extends Two { }
function use(Child f): string { return "one " + f.run(1); }
function use(TwoChild f): string { return "two " + f.both(1, 2); }
print(use(n -> n));
print(use((a, b) -> a + b));
Child[] all = [n -> n, n -> n * 2];
all[0] = n -> n * 3;
print(all[0].run(1) + all[1].run(1));
class Holder {
    public Child field;
    public constructor(Child field) { this.field = field; }
    public function get(): Child { return n -> this.field.run(n) + 100; }
}
print(new Holder(n -> n).get().run(5));

function hot(Child f): int {
    int sum = 0;
    for (int i = 0; i < 3000; i++) { sum += f.run(i); }
    return sum;
}
print(hot(n -> n % 7));

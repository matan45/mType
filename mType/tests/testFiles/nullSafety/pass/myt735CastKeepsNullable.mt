// MYT-735: a cast changes the class of a value, not whether it may be null.
import * from "../../lib/primitives/Int.mt";
class Fruit { public int grams; public constructor(int grams) { this.grams = grams; } }
class Apple extends Fruit { public constructor(int grams) : super(grams) {} }
class Tree { public Fruit? fruit; public constructor(Fruit? fruit) { this.fruit = fruit; } }

function ripe(Fruit? maybe): int {
    if (maybe == null) { return 0; }
    Apple a = (Apple) maybe;
    return a.grams;
}
function checked(Fruit? maybe): int {
    return maybe != null && ((Apple) maybe).grams > 1 ? ((Apple) maybe).grams : 0;
}

Fruit? none = null;
Fruit? some = new Apple(3);
Apple? a = (Apple) none;
Apple? b = (Apple) some;
print(a == null && b != null);
print(ripe(none) + " " + ripe(some));
print(checked(none) + " " + checked(some));
Tree tree = new Tree(new Apple(5));
if (tree.fruit != null) {
    Apple d = (Apple) tree.fruit;
    print(d.grams);
}
if (some isClassOf Apple) {
    Apple e = (Apple) some;
    print(e.grams);
}
function orZero(Fruit? maybe): int {
    if (!(maybe isClassOf Apple)) { return 0; }
    Apple e = (Apple) maybe;
    return e.grams;
}
print(orZero(none) + " " + orZero(some));
int i = (int) 2.5;
Int boxed = (Int) 4;
print(i + boxed);
Object[] cells = [new Apple(8)];
Apple f = (Apple) cells[0];
print(f.grams);

// Expected output:
// true
// 0 3
// 0 3
// 5
// 3
// 0 3
// 6
// 8

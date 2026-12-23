// MYT-735: a conditional expression is nullable when an arm is. What is
// checked in the condition, and nullable targets, keep working.
import * from "../../lib/primitives/Int.mt";
class Apple {
    public int grams;
    public constructor(int grams) { this.grams = grams; }
}
class Fruit { public constructor() {} }
class Pear extends Fruit { public constructor() : super() {} }
class Plum extends Fruit { public constructor() : super() {} }
class Holder {
    public Apple? maybe;
    public Apple sure;
    public constructor(Apple? maybe) { this.maybe = maybe; this.sure = new Apple(0); }
    public function orSure(): Apple { return this.maybe != null ? this.maybe : this.sure; }
}
function grams(Apple? a): int { return a == null ? 0 : a.grams; }
function pick(bool none): Apple? { return none ? null : new Apple(3); }

bool yes = true;
Apple? a = yes ? null : new Apple(1);
Apple? b = yes ? new Apple(2) : null;
print(a == null);
print(grams(b));
print(grams(yes ? null : b));
Apple c = b != null ? b : new Apple(9);
Apple d = a == null ? new Apple(8) : a;
Apple e = !(a != null) ? c : a;
Apple f = a != null ? a : (b != null ? b : c);
print(c.grams + " " + d.grams + " " + e.grams + " " + f.grams);
print(pick(true) == null);
Holder h = new Holder(null);
print(h.orSure().grams);
h.maybe = yes ? null : c;
h.maybe = c;
print(h.orSure().grams);
Int boxed = yes ? 1 : 2;
int plain = yes ? boxed : 5;
Int? none = yes ? null : boxed;
print(boxed + plain);
print(none == null);
int[]? row = yes ? null : [1, 2];
int[] full = row != null ? row : [4];
print(full[0]);
Fruit fruit = yes ? new Pear() : new Plum();
print(fruit isClassOf Pear);
if (b != null) {
    Apple g = yes ? b : c;
    print(g.grams);
}

// Expected output:
// true
// 2
// 0
// 2 8 2 2
// true
// 0
// 2
// 2
// true
// 4
// true
// 2

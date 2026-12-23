import * from "../../lib/primitives/Int.mt";
// Arms of different representations: a raw int or float on one path, a boxed
// value on the other.
value class Money { public int cents; public constructor(int cents) { this.cents = cents; } }
class Item { public int id; public constructor(int id) { this.id = id; } }

function widenLeft(int a, bool c): float { return c ? a : 0.5; }
function widenRight(int a, bool c): float { return c ? 0.25 : a; }
function widenNested(int a, bool c): float { return (c ? (a > 4 ? 1.5 : a) : 2) * 2.0; }
function maybeItem(int a, bool c): Item? { return c ? new Item(a) : null; }
function maybeNullFirst(int a, bool c): Item? { return c ? null : (a > 4 ? new Item(a) : null); }
function maybeBox(int a, bool c): Int? { return c ? new Int(a) : null; }
function alwaysNull(int a): Int? { return null; }
function money(int a, bool c, Money m): Money { return c ? new Money(a) : (a > 4 ? m : new Money(1)); }
function word(int a, bool c, string s): string { return c ? "fixed" : (a > 4 ? s : s + a); }
function boxOf(int a, bool c, Int b): Int { return c ? b : new Int(a); }
function rawThenBoxedCall(int a, bool c): int { return (c ? a : maybeBoxValue(a)) + 1; }
function maybeBoxValue(int a): int { Int? b = maybeBox(a, a > 4); return b == null ? -1 : b.getValue(); }

function count(int from0, int to0): string {
    float f1 = 0.0; float f2 = 0.0; float f3 = 0.0;
    int items = 0; int nulls = 0; int boxes = 0; int cents = 0; int letters = 0; int calls = 0;
    Money m = new Money(1000);
    Int ten = new Int(10);
    for (int i = from0; i < to0; i++) {
        int a = i % 9;
        bool c = i % 2 == 0;
        f1 = f1 + widenLeft(a, c);
        f2 = f2 + widenRight(a, c);
        f3 = f3 + widenNested(a, c);
        Item? x = maybeItem(a, c);
        Item? y = maybeNullFirst(a, c);
        items = items + (x == null ? 0 : x.id) + (y == null ? 0 : y.id * 100);
        if (alwaysNull(a) == null) { nulls++; }
        Int? b = maybeBox(a, c);
        boxes = boxes + (b == null ? 1000 : b.getValue()) + boxOf(a, c, ten).getValue();
        cents = cents + money(a, c, m).cents;
        letters = letters + strLength(word(a, c, "ab"));
        calls = calls + rawThenBoxedCall(a, c);
    }
    return f1 + " " + f2 + " " + f3 + " " + items + " " + nulls + " " + boxes + " " + cents + " " + letters + " " + calls;
}

for (int k = 0; k < 4; k++) { print(count(k * 200, k * 200 + 200)); }

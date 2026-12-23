// MYT-735: a variable declared without a value may be read wherever every path
// has assigned it.
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/exceptions/Exception.mt";
import * from "../../lib/collections/ArrayList.mt";
class Apple {
    public int grams;
    public constructor(int grams) { this.grams = grams; }
}
interface Give { function give(): Apple; }
interface Step { function run(int n): int; }

function branches(int n): int {
    Apple a;
    if (n == 0) { a = new Apple(1); }
    else if (n == 1) { a = new Apple(2); }
    else { return -1; }
    return a.grams;
}
function switched(int n): int {
    Apple a;
    switch (n) {
        case 0: a = new Apple(10); break;
        case 1:
        case 2: a = new Apple(12); break;
        default: throw new Exception("n");
    }
    return a.grams;
}
function matched(int n): int {
    Apple a;
    match (n) {
        case 0 -> { a = new Apple(20); }
        default -> { a = new Apple(21); }
    }
    return a.grams;
}
function looped(): int {
    Apple a;
    while (true) {
        a = new Apple(30);
        if (a.grams > 1) { break; }
    }
    Apple b;
    do { b = new Apple(1); } while (b.grams > 5);
    Apple c;
    for (int i = 0; ; i++) {
        if (i < 3) { continue; }
        c = new Apple(i);
        break;
    }
    return a.grams + b.grams + c.grams;
}
function tried(bool fail): int {
    Apple a;
    try {
        if (fail) { throw new Exception("x"); }
        a = new Apple(40);
    } catch (Exception e) {
        a = new Apple(41);
    }
    Apple b;
    try { print("try"); } finally { b = new Apple(1); }
    return a.grams + b.grams;
}
function returnsInCatch(bool fail): int {
    Apple a;
    try {
        if (fail) { throw new Exception("x"); }
        a = new Apple(50);
    } catch (Exception e) { return 0; }
    return a.grams;
}
function conditions(bool on): int {
    Apple a;
    if (on && (a = new Apple(60)) != null) { return a.grams; }
    Apple b;
    if (!on || (b = new Apple(61)) == null) { return -1; }
    return b.grams;
}
function lambdas(): int {
    Step fact;
    fact = n -> n <= 1 ? 1 : n * fact.run(n - 1);
    Apple later;
    Give give = () -> later;
    later = new Apple(2);
    return fact.run(5) + give.give().grams;
}
function <T> unbounded(T value): bool {
    T held;
    bool empty = held == null;
    held = value;
    return empty && held != null;
}

print(branches(0) + " " + branches(1) + " " + branches(2));
print(switched(0) + " " + switched(1) + " " + switched(2));
print(matched(0) + " " + matched(5));
print(looped());
print(tried(false) + " " + tried(true));
print(returnsInCatch(false) + " " + returnsInCatch(true));
print(conditions(true) + " " + conditions(false));
print(lambdas());
print(unbounded<Int>(new Int(1)));

// Primitives, string and nullable types start with a value.
int count;
string text;
Apple? maybe;
print(count + "[" + text + "]" + (maybe == null));

// A global some function assigns is left to the run time.
Apple shared;
function init(): void { shared = new Apple(70); }
init();
print(shared.grams);
Apple global;
function readGlobal(): int { return global.grams; }
global = new Apple(71);
print(readGlobal());

int[] numbers;
numbers = [1, 2];
print(numbers.length);
ArrayList<Int> list;
list = new ArrayList<Int>();
list.add(new Int(1));
for (Int i : list) {
    Apple inLoop;
    inLoop = new Apple(i.getValue());
    print(inLoop.grams);
}

// Expected output:
// 1 2 -1
// 10 12 12
// 20 21
// 34
// try
// try
// 41 42
// 50 0
// 60 -1
// 122
// true
// 0[]true
// 70
// 71
// 2
// 1

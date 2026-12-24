import * from "../../lib/primitives/Float.mt";
// MYT-738: compiled code answered every equals, lessThan and greaterThan of two
// Float objects with false, and every lessThanOrEqual and greaterThanOrEqual
// with true.
function compare(Float a, Float b, int n): string {
    int equal = 0; int less = 0; int atMost = 0; int greater = 0; int atLeast = 0; int order = 0;
    for (int i = 0; i < n; i++) {
        if (a.equals(b)) { equal++; }
        if (a.lessThan(b)) { less++; }
        if (a.lessThanOrEqual(b)) { atMost++; }
        if (a.greaterThan(b)) { greater++; }
        if (a.greaterThanOrEqual(b)) { atLeast++; }
        order = order + a.compareTo(b);
    }
    return equal + " " + less + " " + atMost + " " + greater + " " + atLeast + " " + order;
}
function same(Float a, Float b): bool { return a.equals(b); }
function notANumber(): float {
    float x = 10.0;
    for (int i = 0; i < 400; i++) { x = x * 10.0; }
    return x - x;
}

print("1 and 2: " + compare(new Float(1.0), new Float(2.0), 2000));
print("2 and 1: " + compare(new Float(2.0), new Float(1.0), 2000));
print("2 and 2: " + compare(new Float(2.0), new Float(2.0), 2000));
print("-0 and 0: " + compare(new Float(-0.0), new Float(0.0), 2000));
Float nan = new Float(notANumber());
print("nan and nan: " + compare(nan, nan, 2000));
print("nan and 1: " + compare(nan, new Float(1.0), 2000));

int hits = 0;
for (int i = 0; i < 1000; i++) { if (same(new Float(0.5), new Float(0.5))) { hits++; } }
print(hits);

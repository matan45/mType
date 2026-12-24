// Null boxes in `==` and `!=` in code that runs long enough to be compiled.

import { Int } from "../../lib/primitives/Int.mt";
import { Float } from "../../lib/primitives/Float.mt";
import { Bool } from "../../lib/primitives/Bool.mt";
import { String } from "../../lib/primitives/String.mt";

class Row {
    // An element that is not set is null.
    public Int[] numbers = new Int[5];
    public Float[] ratios = new Float[3];
    public String[] names = new String[3];
    public Bool[] flags = new Bool[3];

    public constructor() {
        numbers[0] = new Int(0);
        numbers[2] = new Int(1);
        numbers[4] = new Int(2);
        ratios[1] = new Float(1.0);
        ratios[2] = new Float(0.5);
        names[0] = new String("a");
        names[2] = new String("b");
        flags[1] = new Bool(true);
        flags[2] = new Bool(false);
    }
}

function ints(Row row, int times): string {
    int equal = 0; int unequal = 0; int same = 0; int widened = 0; int literal = 0;
    for (int i = 0; i < times; i++) {
        Int? n = row.numbers[i % 5];
        Int? m = row.numbers[(i + 2) % 5];
        int k = i % 3;
        if (n == k) { equal++; }
        if (k != n) { unequal++; }
        if (n == m) { same++; }
        if (n == 1.0) { widened++; }
        if (n == 2) { literal++; }
    }
    return equal + " " + unequal + " " + same + " " + widened + " " + literal;
}

function others(Row row, int times): string {
    int floats = 0; int strings = 0; int bools = 0;
    for (int i = 0; i < times; i++) {
        Float? f = row.ratios[i % 3];
        String? s = row.names[i % 3];
        Bool? b = row.flags[i % 3];
        int one = i % 2;
        string name = i % 2 == 0 ? "a" : "b";
        if (f == one) { floats++; }
        if (f != 0.5) { floats += 10; }
        if (s == name) { strings++; }
        if ("b" != s) { strings += 10; }
        if (b == (i % 2 == 0)) { bools++; }
        if (b != true) { bools += 10; }
    }
    return floats + " " + strings + " " + bools;
}

function isTwo(Int? n): bool { return n == 2; }
function equal(Int? a, Int? b): bool { return a == b; }

Row row = new Row();
print(ints(row, 30000));
print(others(row, 30000));
int hits = 0;
for (int i = 0; i < 20000; i++) {
    Int? n = row.numbers[i % 5];
    if (isTwo(n)) { hits++; }
    if (equal(n, null)) { hits += 10; }
    if (!equal(n, new Int(1))) { hits += 100; }
}
print(hits);

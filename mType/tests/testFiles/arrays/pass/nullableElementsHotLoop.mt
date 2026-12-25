// MYT-749: arrays of nullable and of set elements in compiled code.
import * from "../../lib/primitives/Int.mt";

function fill(int size): Int?[] {
    Int?[] values = new Int?[size];
    for (int i = 0; i < size; i++) {
        if (i % 3 != 0) { values[i] = i; }
    }
    return values;
}

function sum(Int?[] values): int {
    int total = 0;
    for (int i = 0; i < values.length; i++) {
        Int? value = values[i];
        total += value == null ? 1 : value;
    }
    for (Int? value : values) {
        if (value == null) { total += 1; }
    }
    return total;
}

function sumSet(Int[] values): int {
    int total = 0;
    for (int i = 0; i < values.length; i++) { total += values[i]; }
    for (Int value : values) { total += value; }
    return total;
}

int all = 0;
for (int round = 0; round < 300; round++) { all += sum(fill(9)); }
print(all);
Int[] set = [1, 2, 3, 4];
all = 0;
for (int round = 0; round < 5000; round++) { all += sumSet(set); }
print(all);

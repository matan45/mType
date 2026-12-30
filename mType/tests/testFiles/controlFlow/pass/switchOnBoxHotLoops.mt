// Boxed values, null among them, in loops that are compiled to machine code.

import { Int } from "../../lib/primitives/Int.mt";
import { Float } from "../../lib/primitives/Float.mt";
import { Bool } from "../../lib/primitives/Bool.mt";
import { String } from "../../lib/primitives/String.mt";

function classify(Int? value): int {
    switch (value) {
        case 1: return 10;
        case 2: return 20;
        case 3.0: return 30;
        case null: return 1;
        default: return 0;
    }
}

function pick(Int? value, Int boxed): int {
    match (value) {
        case boxed -> { return 5; }
        case 2 -> { return 7; }
        case null -> { return 11; }
        default -> { return 13; }
    }
    return 0;
}

function loop(Int?[] values, int rounds): int {
    int sum = 0;
    for (int n = 0; n < rounds; n++) {
        switch (values[n % 5]) {
            case 1: sum += 1; break;
            case 2: sum += 2; break;
            default: sum += 100;
        }
        sum += classify(values[n % 5]);
    }
    return sum;
}

function flags(Bool on, Bool off, Float half, int rounds): int {
    int sum = 0;
    for (int n = 0; n < rounds; n++) {
        Bool flag = n % 2 == 0 ? on : off;
        switch (flag) {
            case true: sum += 1; break;
            case false: sum += 3; break;
        }
        match (half) {
            case 1 -> { sum += 1000; }
            case 0.5 -> { sum += 5; }
        }
    }
    return sum;
}

// The element that is not set is null.
Int?[] values = new Int?[5];
values[0] = new Int(1);
values[1] = new Int(2);
values[2] = new Int(3);
values[4] = new Int(9);
print("" + loop(values, 20000));
print("" + flags(new Bool(true), new Bool(false), new Float(0.5), 20000));
int sum = 0;
Int one = new Int(1);
for (int n = 0; n < 20000; n++) {
    sum += pick(values[n % 5], one);
}
print("" + sum);
int total = 0;
Int three = new Int(3);
for (int n = 0; n < 20000; n++) {
    switch (n % 4) {
        case three: total += 1; break;
        case 1.0: total += 10; break;
    }
}
print("" + total);

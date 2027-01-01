// Regression test for MYT-114.
// Awaits, one after the other, of promises that are settled already: each goes
// on at once, in the order of the code. The event loop once hung here.

import { Int } from "../../lib/primitives/Int.mt";

print("=== Sequential Awaits Same Tick ===");

function async step(int n): Promise<Int> {
    return new Int(n);
}

function async driver(): Promise<Int> {
    print("driver: before step 1");
    Int a = await step(1);
    print("driver: after step 1 value=" + a);

    print("driver: before step 2");
    Int b = await step(2);
    print("driver: after step 2 value=" + b);

    print("driver: before step 3");
    Int c = await step(3);
    print("driver: after step 3 value=" + c);

    int sum = a.getValue() + b.getValue() + c.getValue();
    return new Int(sum);
}

function async main(): Promise<Int> {
    Int total = await driver();
    print("main: total=" + total);
    print("OK");
    return total;
}

main();

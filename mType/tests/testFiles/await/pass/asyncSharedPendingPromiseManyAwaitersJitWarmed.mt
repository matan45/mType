// MYT-684: many calls of one compiled function wait for one promise; they go on
// in the order in which they began to wait.
import { Int } from "../../lib/primitives/Int.mt";

int resumed = 0;
int outOfOrder = 0;

function async later(): Promise<Int> { await delay(3); return 1000; }

function async reader(int i, Promise<Int> source): Promise<Int> {
    int value = (await source).getValue();
    if (value == 1000) {
        if (resumed != i) { outOfOrder = outOfOrder + 1; }
        resumed = resumed + 1;
    }
    return value + i;
}

function async settled(): Promise<Int> { return 1; }

function async main(): Promise<void> {
    int warm = 0;
    for (int i = 0; i < 300; i++) { warm = warm + (await reader(i, settled())).getValue(); }
    Promise<Int> shared = later();
    Promise<Int>[] readers = new Promise<Int>[500];
    for (int i = 0; i < 500; i++) { readers[i] = reader(i, shared); }
    print("resumed before the promise settled: " + resumed);
    int sum = 0;
    for (int i = 499; i >= 0; i--) { sum = sum + (await readers[i]).getValue(); }
    print("warm " + warm + ", sum " + sum);
    print("resumed " + resumed + ", out of order " + outOfOrder);
}

main();

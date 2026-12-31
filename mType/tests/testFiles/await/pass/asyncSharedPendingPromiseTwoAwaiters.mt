// MYT-684: one pending promise with several awaiters: all go on, in the order
// in which they began to wait, before whoever waits for one of them.
import { Int } from "../../lib/primitives/Int.mt";

function async source(): Promise<Int> {
    await delay(3);
    print("source settles");
    return 5;
}

function async reader(string name, Promise<Int> shared): Promise<void> {
    print(name + " waits");
    Int value = await shared;
    print(name + " got " + value.getValue());
}

function async main(): Promise<void> {
    Promise<Int> shared = source();
    Promise<void> one = reader("one", shared);
    Promise<void> two = reader("two", shared);
    Promise<void> three = reader("three", shared);
    print("all wait");
    await three;
    print("three is done");
    await one;
    await two;
    Int again = await shared;
    print("main got " + again.getValue());
}

main();

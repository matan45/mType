// MYT-684: two calls that wait at the same time: the shorter wait ends first,
// whichever call was made first.
import { Int } from "../../lib/primitives/Int.mt";

function async slow(string name, int ms): Promise<Int> {
    print(name + " starts");
    await delay(ms);
    print(name + " ends");
    return ms;
}

function async main(): Promise<void> {
    Promise<Int> first = slow("long", 60);
    Promise<Int> second = slow("short", 5);
    print("both started");
    int sum = (await first).getValue();
    sum = sum + (await second).getValue();
    print("sum " + sum);
}

main();

// MYT-684, MYT-696: a program that waits 12000 times runs to its end. (The loop
// stopped after 10000 turns, and the program ended without a word.)
import { Int } from "../../lib/primitives/Int.mt";

function async main(): Promise<Int> {
    int waits = 0;
    for (int i = 0; i < 12000; i++) {
        await delay(0);
        waits = waits + 1;
    }
    print("waited " + waits + " times");
    return waits;
}

print("start");
Int waits = await main();
print("end " + waits.getValue());

// MYT-684, MYT-696: one wait of more than ten seconds. (The loop stopped after
// ten, and the program ended without a word.) The slowest test of the suite.
import { Int } from "../../lib/primitives/Int.mt";

function async waitLong(): Promise<Int> {
    await delay(11500);
    return 1;
}

print("start");
Int one = await waitLong();
print("end " + one.getValue());

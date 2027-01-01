// An endless recursion of a compiled async function is an error, twice, and
// the program goes on after the first.
import { Int } from "../../lib/primitives/Int.mt";
import { Exception } from "../../lib/exceptions/Exception.mt";

function async depth(int n): Promise<Int> {
    if (n == 0) { return new Int(0); }
    Int below = await depth(n - 1);
    return new Int(below.getValue() + 1);
}

for (int i = 0; i < 300; i++) { await depth(30); }
try {
    await depth(-1);
} catch (Exception e) {
    print("caught, and then " + (await depth(500)).getValue());
}
await depth(-1);

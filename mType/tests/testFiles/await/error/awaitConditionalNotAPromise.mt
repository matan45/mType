// Error: one of the two values of the condition is no promise.

import { Int } from "../../lib/primitives/Int.mt";

function async five(): Promise<Int> {
    return new Int(5);
}

bool isReady = strLength("abc") == 3;
print(await (isReady ? "text" : "other"));

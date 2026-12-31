// Error: an array of promises is no promise.

import { Int } from "../../lib/primitives/Int.mt";

function async five(): Promise<Int> {
    return new Int(5);
}

Promise<Int>[] all = [five(), five()];
await all;

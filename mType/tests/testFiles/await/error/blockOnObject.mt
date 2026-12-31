// Error: an Object may be a promise, but nothing says of what: cast it first.

import { Int } from "../../lib/primitives/Int.mt";

function async five(): Promise<Int> {
    return new Int(5);
}

Object promise = five();
print(blockOn(promise));

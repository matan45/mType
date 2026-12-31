// Error: the promise may be null; ask for null first.

import { Int } from "../../lib/primitives/Int.mt";

class Holder {
    public static Promise<Int>? promise = null;
}

print(blockOn(Holder::promise));

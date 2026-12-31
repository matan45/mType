// Error: the promise is settled by the code that waits for it. Nothing is left
// to run then, and waiting on would never end.

import * from "../../lib/exceptions/Exception.mt";
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/reflect/Class.mt";
import * from "../../lib/reflect/Method.mt";

// A task that waits with blockOn for its own promise.
class Work {
    public static Promise<Int>? own = null;

    public constructor() { }

    public function waitForOwn(): int {
        Promise<Int>? promise = Work::own;
        if (promise == null) {
            return 0;
        }
        return blockOn(promise).getValue();
    }

    public function async run(): Promise<Int> {
        await delay(1);
        return new Int(this.waitForOwn());
    }
}

Work work = new Work();
Promise<Int> promise = (Promise<Int>) work.getClass().getMethod("run", 0).invoke(work, new Object[0]);
Work::own = promise;
print(blockOn(promise));

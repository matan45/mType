// blockOn in code that is compiled: 5000 calls, every 500th has to wait.

import * from "../../lib/exceptions/RuntimeException.mt";
import * from "../../lib/primitives/Int.mt";

class Counter {
    public int waits = 0;
    public int refused = 0;

    public constructor() { }

    public function async next(int i): Promise<Int> {
        if (i % 500 == 0) {
            await delay(0);
            this.waits = this.waits + 1;
        }
        if (i % 1000 == 999) {
            throw new RuntimeException("no " + i);
        }
        return new Int(i);
    }

    public function read(int i): int {
        return blockOn(this.next(i));
    }

    public function readOrZero(int i): int {
        try {
            return this.read(i);
        } catch (RuntimeException e) {
            this.refused = this.refused + 1;
            return 0;
        }
    }
}

function sum(Counter counter, int n): int {
    int total = 0;
    for (int i = 0; i < n; i = i + 1) {
        total = total + counter.readOrZero(i);
    }
    return total;
}

Counter counter = new Counter();
print(sum(counter, 5000));
print(counter.waits + " " + counter.refused);

// The same loop at the top level.
int total = 0;
for (int i = 0; i < 5000; i++) {
    total = total + blockOn(counter.next(i % 999));
}
print(total);

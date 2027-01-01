// Async functions that call themselves more often than compiled calls can nest
// on the native stack: settled, waiting at the bottom, and failing there.
import { Int } from "../../lib/primitives/Int.mt";
import { Exception } from "../../lib/exceptions/Exception.mt";
import { IllegalStateException } from "../../lib/exceptions/IllegalStateException.mt";

function async depth(int n, int wait, bool fail): Promise<Int> {
    if (n == 0) {
        if (wait > 0) { await delay(wait); }
        if (fail) { throw new IllegalStateException("bottom " + wait); }
        return new Int(0);
    }
    Int below = await depth(n - 1, wait, fail);
    return new Int(below.getValue() + 1);
}

class Walker {
    private int steps = 0;

    public function async walk(int n): Promise<Int> {
        if (n == 0) { return new Int(this.steps); }
        this.steps = this.steps + 1;
        Int below = await this.walk(n - 1);
        return new Int(below.getValue() + 1);
    }
}

int wrong = 0;
for (int i = 0; i < 300; i++) {
    if ((await depth(30, 0, false)).getValue() != 30) { wrong++; }
    if ((await new Walker().walk(20)).getValue() != 40) { wrong++; }
}
print("warm, wrong " + wrong);
for (int d = 100; d <= 900; d = d + 400) {
    print("settled " + (await depth(d, 0, false)).getValue());
}
print("waits " + (await depth(800, 1, false)).getValue());
print("method " + (await new Walker().walk(900)).getValue());
for (int wait = 0; wait < 2; wait++) {
    try {
        await depth(800, wait, true);
    } catch (Exception e) {
        print("caught " + e.getMessage());
    }
}

// Expected output:
// warm, wrong 0
// settled 100
// settled 500
// settled 900
// waits 800
// method 1800
// caught bottom 0
// caught bottom 1

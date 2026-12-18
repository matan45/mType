// MYT-560 spike: V1, a direct call (the floor).
// One of five variants timed against each other (direct call, Method.invoke,
// a script-side bound handle, a lambda, and a native pre-bound handle that
// exists only as an uncommitted spike patch); the numbers and the decision
// are in docs/spikes/MYT-560-method-handles.md.
// TARGET: ~0.5-2s JIT-on and --no-jit. 10 rounds x 120,000 calls of
// HandleTarget.add(Arg), the method reflection_invoke_hot invokes.

import * from "../lib/reflect/Class.mt";

class Arg {
    public int v;

    public constructor(int v) {
        this.v = v;
    }
}

class HandleTarget {
    public int sum;

    public constructor() {
        this.sum = 0;
    }

    public function add(Arg a): void {
        this.sum = this.sum + a.v;
    }
}

// Static methods, not top-level functions (MYT-646; see reflection_invoke_hot).
class Driver {
    public static function run(HandleTarget t, Arg a, int n): void {
        for (int i = 0; i < n; i = i + 1) {
            t.add(a);
        }
    }
}

int ROUNDS = 10;
int PER_ROUND = 120000;

HandleTarget target = new HandleTarget();
Arg arg = new Arg(3);

for (int r = 0; r < ROUNDS; r = r + 1) {
    Driver::run(target, arg, PER_ROUND);
}

print("reflection_handle_direct_hot sum=" + target.sum + " calls=" + (ROUNDS * PER_ROUND));

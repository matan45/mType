// MYT-560 spike: V5, a lambda that calls the method: the ceiling a VM-level
// handle (a Method turned into a real lambda value) could reach.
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

interface AddFn {
    function apply(Arg a): void;
}

// Static methods, not top-level functions (MYT-646; see reflection_invoke_hot).
class Driver {
    public static function run(AddFn f, Arg a, int n): void {
        for (int i = 0; i < n; i = i + 1) {
            f.apply(a);
        }
    }
}

int ROUNDS = 10;
int PER_ROUND = 120000;

HandleTarget target = new HandleTarget();
Arg arg = new Arg(3);
AddFn fn = a -> { target.add(a); };
for (int r = 0; r < ROUNDS; r = r + 1) {
    Driver::run(fn, arg, PER_ROUND);
}

print("reflection_handle_lambda_hot sum=" + target.sum + " calls=" + (ROUNDS * PER_ROUND));

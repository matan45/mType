// MYT-560 spike: V3, a library-level pre-bound handle written in mType
// (Method.bind(receiver) returning an object with call(args)), sketched here
// as a script class over Method.invoke.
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

class BoundMethod {
    private Method method;
    private Object receiver;

    public constructor(Method method, Object receiver) {
        this.method = method;
        this.receiver = receiver;
    }

    public function call(Object[] args): Object {
        return this.method.invoke(this.receiver, args);
    }
}

// Static methods, not top-level functions (MYT-646; see reflection_invoke_hot).
class Driver {
    public static function run(BoundMethod h, Object[] args, int n): void {
        for (int i = 0; i < n; i = i + 1) {
            h.call(args);
        }
    }
}

int ROUNDS = 10;
int PER_ROUND = 120000;

HandleTarget target = new HandleTarget();
Arg arg = new Arg(3);
BoundMethod bound = new BoundMethod(Class::forName("HandleTarget").getMethod("add", 1), target);
Object[] args = new Object[1];
args[0] = arg;
for (int r = 0; r < ROUNDS; r = r + 1) {
    Driver::run(bound, args, PER_ROUND);
}

print("reflection_handle_bound_hot sum=" + target.sum + " calls=" + (ROUNDS * PER_ROUND));

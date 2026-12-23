import * from "../../lib/primitives/Int.mt";

import * from "../../lib/reflect/Class.mt";
import * from "../../lib/reflect/Method.mt";

// A reflective async call is started at one call depth and goes on, after its
// wait, while the script waits at another one: deeper, shallower, with other
// locals on the stack.
class Worker {
    public static int log = 0;
    public function async twice(int n): Promise<Int> {
        int a = n * 2;
        await delay(2);
        int b = a + 1;
        await delay(2);
        Worker::log = Worker::log + 1;
        return new Int(a * 1000 + b);
    }
}

int starts = 0;
function start(Worker w, int n): Object {
    int x = n + 1;
    int y = n + 2;
    starts = starts + 1;
    Object p = begin(w, n);
    starts = starts + x + y - 2 * n - 3;
    return p;
}

function begin(Worker w, int n): Object {
    Method m = w.getClass().getMethod("twice", 1);
    Object[] args = new Object[1];
    args[0] = new Int(n);
    return m.invoke(w, args);
}

function async waitDeep(Object p, int depth): Promise<Int> {
    int mine = depth * 7;
    if (depth == 0) { Object r0 = await p; return (Int) r0; }
    Int r = await waitDeep(p, depth - 1);
    return new Int(r.getValue() + mine);
}

function value(Object o): int { return ((Int) o).getValue(); }

Worker w = new Worker();
Object one = start(w, 5);
int marker = 77;
print(value(await one) + " " + marker + " " + starts);
Object two = start(w, 6);
print((await waitDeep(two, 4)).getValue() + " " + starts);
Object three = start(w, 7);
Object four = begin(w, 8);
await delay(20);
print(value(await four) + " " + value(await three) + " " + Worker::log);

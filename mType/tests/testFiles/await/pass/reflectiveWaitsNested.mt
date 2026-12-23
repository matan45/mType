import * from "../../lib/primitives/Int.mt";

import * from "../../lib/exceptions/Exception.mt";
import * from "../../lib/reflect/Class.mt";
import * from "../../lib/reflect/Method.mt";

// Many reflective async calls at once. Their bodies go through functions
// that were compiled while nothing waited, so some of the waits happen in
// place, one inside another.
function async step(int i): Promise<Int> {
    if (i >= 300) { await delay(1 + i % 5); }
    return new Int(i);
}

function async compiled(int i): Promise<Int> {
    Int v = await step(i);
    return new Int(v.getValue() + 1);
}

class Worker {
    public function async run(int i): Promise<Int> {
        await delay(1 + i % 3);
        int a = (await compiled(i)).getValue();
        int b = (await compiled(i + 1)).getValue();
        return new Int(a * 10000 + b);
    }

    public function async recover(int i): Promise<Int> {
        int result = 0;
        try {
            await delay(1);
            if (i % 2 == 0) { await delayReject(1, new Exception("rejected " + i)); }
            result = i;
        } catch (Exception e) {
            result = -i;
        }
        return new Int(result);
    }
}

for (int i = 0; i < 250; i++) {
    if ((await compiled(i)).getValue() != i + 1) { print("wrong " + i); }
}

Worker w = new Worker();
Method run = w.getClass().getMethod("run", 1);
Method recover = w.getClass().getMethod("recover", 1);
Object[] running = new Object[40];
Object[] recovering = new Object[40];
for (int i = 0; i < 40; i++) {
    Object[] args = new Object[1];
    args[0] = new Int(400 + i);
    running[i] = run.invoke(w, args);
    recovering[i] = recover.invoke(w, args);
}
int wrong = 0;
for (int i = 39; i >= 0; i--) {
    Object r = await running[i];
    int n = 400 + i;
    if (((Int) r).getValue() != (n + 1) * 10000 + n + 2) { wrong = wrong + 1; }
    Object s = await recovering[i];
    int expected = n;
    if (n % 2 == 0) { expected = -n; }
    if (((Int) s).getValue() != expected) { wrong = wrong + 1; }
}
print("wrong: " + wrong);

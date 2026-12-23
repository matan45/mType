// An async lambda may await although the function, method or constructor it is
// written in is not async.
import * from "../../lib/primitives/Int.mt";

interface Step { function async run(int n): Promise<Int>; }

function doubler(): Step {
    return async n -> { await delay(1); return new Int(n * 2); };
}

class Counter {
    public int base;
    public Step step;
    public constructor(int base) {
        this.base = base;
        this.step = async n -> { await delay(1); return new Int(n + this.base); };
    }
    public function times(): Step {
        return async n -> { Int d = await doubler().run(n); return new Int(d.getValue() * this.base); };
    }
}

Int a = await doubler().run(4);
print(a.getValue());
Counter counter = new Counter(10);
Int b = await counter.step.run(4);
print(b.getValue());
Int c = await counter.times().run(4);
print(c.getValue());

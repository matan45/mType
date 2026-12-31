// MYT-693: an async method of a value class that changes this: the variable it
// is called on gets what the method did before it first waited. After that the
// caller goes on, and the method reads its own copy.
import { Int } from "../../lib/primitives/Int.mt";

value class Counter {
    public int n;
    public constructor(int n) { this.n = n; }
    public function async settled(): Promise<Int> { this.n = this.n + 10; return this.n; }
    public function async waits(): Promise<Int> {
        this.n = this.n + 100;
        await delay(1);
        return this.n;
    }
}

Counter counter = new Counter(1);
Int one = await counter.settled();
print("settled: " + one.getValue() + ", the variable " + counter.n);
Promise<Int> call = counter.waits();
print("waits: the variable " + counter.n);
counter.n = 5;
print("ended: " + (await call).getValue() + ", the variable " + counter.n);

// MYT-699: what an async method of a value class may change. The caller gets the
// value object back at the first wait: before it every change of `this` is
// kept. After it the method may change what it does not hold itself: a local, an
// array, an object of an ordinary class, a static field.
import { Int } from "../../lib/primitives/Int.mt";

interface Task { function run(): void; }

class Log {
    public int lines;
    public constructor() { this.lines = 0; }
    public function add(): void { this.lines = this.lines + 1; }
    public function async addLater(): Promise<void> {
        await delay(1);
        this.lines = this.lines + 10;
    }
}

value class Step {
    public int size;
    public constructor(int size) { this.size = size; }
    public function grow(): void { this.size = this.size + 1; }
}

value class Counter {
    public static int finished = 0;
    public int n;
    public int[] seen;
    public Log log;
    public Step step;

    public constructor(int n, Log log) {
        this.n = n;
        this.seen = new int[2];
        this.log = log;
        this.step = new Step(1);
    }

    public function grow(): void { this.n = this.n + 1; }
    public function sum(): int { return this.n + this.step.size; }
    public function note(): void { this.log.add(); this.seen[1] = this.seen[1] + 1; }

    public function async before(): Promise<Int> {
        this.n = this.n + 10;
        n += 100;
        this.n++;
        n--;
        grow();
        this.step.size = 5;
        this.step.grow();
        for (int i = 0; i < 3; i++) { this.n += 1000; }
        await delay(1);
        return new Int(this.sum());
    }

    public function async after(): Promise<Int> {
        await delay(1);
        int n = this.n;
        n = n + 1;
        n++;
        this.seen[0] = n;
        this.log.lines = this.log.lines + 1;
        this.log.add();
        this.note();
        await this.log.addLater();
        Counter::finished = Counter::finished + 1;
        return new Int(n);
    }

    // What the lambda waits for does not hold up the method.
    public function async besideLambda(): Promise<Int> {
        Log log = this.log;
        Task task = () -> { log.add(); };
        task.run();
        for (int i = 0; i < 2; i++) { this.n = this.n + i; }
        return new Int(this.n);
    }

    public function async next(): Promise<Counter> {
        await delay(1);
        return new Counter(this.n + 1, this.log);
    }

    // Not async: the caller gets the value object back when it returns.
    public function waited(): void {
        blockOn(delay(1));
        this.n = this.n * 2;
    }
}

Log log = new Log();
Counter counter = new Counter(1, log);
print("before: " + (await counter.before()).getValue() + ", then " + counter.n + " and " + counter.step.size);
print("after: " + (await counter.after()).getValue() + ", then " + counter.n);
print("seen " + counter.seen[0] + ", " + counter.seen[1] + ", lines " + log.lines + ", finished " + Counter::finished);
print("beside a lambda: " + (await counter.besideLambda()).getValue() + ", lines " + log.lines);
counter = await counter.next();
print("next: " + counter.n);
counter.waited();
print("waited: " + counter.n);

// An async method of a value class works on its own copy: what it changes after
// its wait does not reach the variable it was called on, nor what the caller
// changes meanwhile the method.
import { Int } from "../../lib/primitives/Int.mt";

value class Meter {
    public int n;
    public constructor(int n) { this.n = n; }
    public function async read(): Promise<Int> {
        int before = this.n;
        await delay(1);
        return before * 100 + this.n;
    }
}

function async readBoth(Meter a, Meter b): Promise<Int> {
    Promise<Int> one = a.read();
    a.n = 50;
    Promise<Int> two = a.read();
    b.n = b.n + 1;
    int sum = (await one).getValue() * 10000 + (await two).getValue();
    return sum + b.n * 100000000;
}

function async main(): Promise<void> {
    Meter a = new Meter(1);
    Meter b = new Meter(2);
    Promise<Int> read = readBoth(a, b);
    a.n = 7;
    print("called " + a.n + " " + b.n);
    print((await read).getValue());
    print(a.n + " " + b.n);
}

main();

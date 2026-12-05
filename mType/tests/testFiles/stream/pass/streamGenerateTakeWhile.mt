// MYT-579: Streams::generate is infinite; takeWhile ends it at the first
// rejected element (stateful supplier through a captured object).
import * from "../../lib/stream/Stream.mt";
import * from "../../lib/stream/Streams.mt";
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/functional/Supplier.mt";

class Counter {
    public int n;
    constructor() { this.n = 0; }
}

Counter c = new Counter();
Supplier<Int> next = () -> { c.n = c.n + 1; return new Int(c.n * c.n); };
print(Streams::generate<Int>(next).takeWhile(x -> x.getValue() < 50).joinToString(" "));
print("supplier calls " + c.n);

// Expected output:
// 1 4 9 16 25 36 49
// supplier calls 8

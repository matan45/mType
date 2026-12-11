// MYT-614 (item 2), hot variant: an int literal passed to an interface method
// inherited from a parent interface, in a loop that is OSR compiled and a
// function that is compiled after 100 calls. The argument is now boxed at the
// call site like a class-receiver argument, so the compiled call (and the
// JIT's inliner, which copies a boxed parameter from the boxed stack) sees a
// boxed Int.
import * from "../../lib/primitives/Int.mt";

interface Sink<T> {
    function accept(T item): void;
}

interface TotalSink<T> extends Sink<T> {
    function total(): int;
}

class Adder implements TotalSink<Int> {
    int sum;

    constructor() {
        this.sum = 0;
    }

    public function accept(Int item): void {
        this.sum = this.sum + item.getValue();
    }

    public function total(): int {
        return this.sum;
    }
}

function feed(TotalSink<Int> sink, int n): void {
    for (int i = 0; i < n; i = i + 1) {
        sink.accept(i);
    }
}

function main(): void {
    Adder adder = new Adder();
    for (int r = 0; r < 150; r = r + 1) {
        feed(adder, 700);
    }
    print("total=" + adder.total());
}
main();

// Expected output:
// total=36697500

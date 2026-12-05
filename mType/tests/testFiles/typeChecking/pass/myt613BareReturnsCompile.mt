// MYT-613: what stays legal now that `return <value>;` is rejected where
// there is nothing to return to: a bare `return;` in a void function, a void
// method and a constructor, and a value returned from a lambda written in a
// void function (the lambda has its own return type).

import * from "../../lib/functional/Supplier.mt";
import * from "../../lib/primitives/Int.mt";

class Gate {
    public int passed;
    public constructor(int limit) {
        this.passed = 0;
        if (limit <= 0) { return; }
        this.passed = limit;
    }
    public function pass(int n): void {
        if (n > this.passed) { return; }
        this.passed = this.passed - n;
    }
}

function early(int n): void {
    if (n < 0) {
        print("negative");
        return;
    }
    print("non-negative");
}

function lambdaInVoid(): void {
    Supplier<Int> seven = () -> { return new Int(7); };
    print("lambda value: " + seven.get().getValue());
}

early(-1);
early(1);
Gate closed = new Gate(0);
Gate open = new Gate(5);
open.pass(9);
open.pass(2);
print("gates: " + closed.passed + " " + open.passed);
lambdaInVoid();

// Expected output:
// negative
// non-negative
// gates: 0 3
// lambda value: 7

// MYT-346: polymorphic IC variant. Two value classes (CounterA, CounterB)
// share a `bumpAndGet` method shape; alternating receivers in a hot loop
// exercise the per-arm materialisation path in emitInlinedMethodCallPoly.
//
// MYT-631: called on a variable, the changed value is written back into the
// variable, so each counter counts: 2 * (1 + 2 + ... + 500). One call site
// that sees both classes through an interface-typed element runs on a copy
// (the materialised receiver of MYT-346), and every call returns 1.

interface Bumper {
    function bumpAndGet(): int;
}

value class CounterA implements Bumper {
    public int n;

    public constructor(int n) {
        this.n = n;
    }

    public function bumpAndGet(): int {
        this.n = this.n + 1;
        return this.n;
    }
}

value class CounterB implements Bumper {
    public int n;

    public constructor(int n) {
        this.n = n;
    }

    public function bumpAndGet(): int {
        this.n = this.n + 1;
        return this.n;
    }
}

CounterA a = new CounterA(0);
CounterB b = new CounterB(0);
int total = 0;
for (int i = 0; i < 1000; i = i + 1) {
    if (i % 2 == 0) {
        total = total + a.bumpAndGet();
    } else {
        total = total + b.bumpAndGet();
    }
}
print(total);

Bumper[] both = new Bumper[2];
both[0] = new CounterA(0);
both[1] = new CounterB(0);
int copies = 0;
for (int i = 0; i < 1000; i = i + 1) {
    copies = copies + both[i % 2].bumpAndGet();
}
print(copies);

// Expected output:
// 250500
// 1000

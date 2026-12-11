// MYT-167 F-e: a field-writing method on a value-class receiver. The JIT does
// not inline it against the value object (VALUE_OBJECT_WRITES_FIELDS): the
// call runs on a temp ObjectInstance.
//
// MYT-631: called on a variable, the changed value is written back into the
// variable (C#'s rule for a struct), so the counter counts: 1 + 2 + ... + 200.
// The call used to run on a copy that was dropped (each call returned 1).
// Called through an interface-typed variable it still runs on a copy: that
// is the temp-instance path this fixture was written for, and each call
// returns 1.

interface Bumper {
    function bumpAndGet(): int;
}

value class Counter implements Bumper {
    public int n;

    public constructor(int n) {
        this.n = n;
    }

    public function bumpAndGet(): int {
        this.n = this.n + 1;
        return this.n;
    }
}

Counter c = new Counter(0);
int total = 0;
for (int i = 0; i < 200; i = i + 1) {
    total = total + c.bumpAndGet();
}
print(total);

Bumper viaInterface = new Counter(0);
int copies = 0;
for (int i = 0; i < 200; i = i + 1) {
    copies = copies + viaInterface.bumpAndGet();
}
print(copies);

// Expected output:
// 20100
// 200

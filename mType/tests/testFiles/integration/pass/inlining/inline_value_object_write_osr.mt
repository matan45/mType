// MYT-346: regression — value-class method that writes its own field, called
// from a loop hot enough to OSR. Pre-fix the JIT inlined the body against a
// VALUE_OBJECT-tagged local-0; SET_FIELD_CACHED's CoW path wrote to the
// operand-stack slot of LOAD_LOCAL instead of local-0, so subsequent reads
// returned the unchanged 0 and total stayed at the OSR-threshold count.
// Post-fix the inliner materialises a temp ObjectInstance into local-0
// (jit_materialise_value_receiver_into_local) before emitting the body.
// Companion to inline_value_object_write_skip.mt (N=200, sub-OSR-threshold).
//
// MYT-631: called on a variable, the changed value is written back into the
// variable, so the counter counts: 1 + 2 + ... + 1000. Through an
// interface-typed variable the call runs on a copy (the materialised
// receiver of MYT-346) and every call returns 1.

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
for (int i = 0; i < 1000; i = i + 1) {
    total = total + c.bumpAndGet();
}
print(total);

Bumper viaInterface = new Counter(0);
int copies = 0;
for (int i = 0; i < 1000; i = i + 1) {
    copies = copies + viaInterface.bumpAndGet();
}
print(copies);

// Expected output:
// 500500
// 1000

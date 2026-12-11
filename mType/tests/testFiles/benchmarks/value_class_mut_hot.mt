// TARGET: ~1-3s on dev machine. Adjust N if first run lands outside that range.
// Companion to inline_value_object_hot.mt (read-only value-class receiver).
// This benchmark drives the field-writing variant — bumpAndGet mutates this.n
// inside the call. MYT-631: the changed value is written back into `c` (C#'s
// rule for a struct; see inline_value_object_write_skip.mt), so the counter
// counts and total = 1 + 2 + ... + N. The call used to run on a copy that
// was dropped, each call returning 1. What is measured is the cost of a
// write-back call: build the instance, call, turn it back into a value
// object and store it.
//
// MYT-346: pre-fix this produced total=500 under --jit (the OSR threshold);
// the inliner inlined the body against a VALUE_OBJECT-tagged local-0 and
// SET_FIELD_CACHED's CoW path wrote to the wrong slot. Fixed by teaching the
// inliner to materialise a temp ObjectInstance into local-0 for value-class
// write methods (INLINE_VALUE_REQUIRES_MATERIALISATION eligibility variant).
// Kept as both a perf benchmark and a regression canary.

value class Counter {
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

int N = 2000000;
int total = 0;
for (int i = 0; i < N; i = i + 1) {
    total = total + c.bumpAndGet();
}
print("value_class_mut_hot total=" + total);

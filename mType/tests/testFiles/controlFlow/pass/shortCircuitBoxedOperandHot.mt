// MYT-572 (JIT fix): a short-circuit && / || whose right operand is a boxed
// value (a field, a local of a boxed-mode function, a call result) and whose
// left operand is a comparison. The two paths reach the merge label with
// different representations: the jump path leaves the raw condition, the
// fall-through path a boxed value. The JIT typed the merge by the fall-through
// path, so after tier-up the jump path returned the stale boxed slot: here the
// old boxed `count`, which is truthy, so `count < max && more` was true when
// count had reached max. Each method runs 3000 times; every answer is checked.
class Src {
    int i;
    int n;
    constructor(int n) { this.i = 0; this.n = n; }
    public function hasNext(): bool { return this.i < this.n; }
}

class Gate {
    int count;
    int max;
    bool more;
    Src src;
    constructor(int count, int max, bool more) {
        this.count = count;
        this.max = max;
        this.more = more;
        this.src = new Src(5);
    }
    public function andField(): bool { return this.count < this.max && this.more; }
    public function andCall(): bool { return this.count < this.max && this.src.hasNext(); }
    public function andLocal(): bool {
        bool m = this.more;
        return this.count < this.max && m;
    }
    public function orField(): bool { return this.count >= this.max || this.more; }
    public function andStored(): bool {
        bool r = this.count < this.max && this.more;
        return r;
    }
}

int wrong = 0;
int trues = 0;
for (int i = 0; i < 3000; i++) {
    // count = i % 4, max = 2: the left comparison alternates true/false.
    Gate g = new Gate(i % 4, 2, true);
    bool expectAnd = (i % 4) < 2;
    bool expectOr = true;
    if (g.andField() != expectAnd) { wrong = wrong + 1; }
    if (g.andCall() != expectAnd) { wrong = wrong + 1; }
    if (g.andLocal() != expectAnd) { wrong = wrong + 1; }
    if (g.orField() != expectOr) { wrong = wrong + 1; }
    if (g.andStored() != expectAnd) { wrong = wrong + 1; }
    Gate h = new Gate(i % 4, 2, false);
    if (h.andField() != false) { wrong = wrong + 1; }
    if (h.orField() != ((i % 4) >= 2)) { wrong = wrong + 1; }
    if (g.andField()) { trues = trues + 1; }
}
print("wrong answers: " + wrong);
print("andField true: " + trues);

// Expected output:
// wrong answers: 0
// andField true: 1500

// MYT-610: JIT-compiled code builds `new` multi-dim arrays through the same
// factory as the interpreter (createMultiArrayFromJit), so their levels are
// typed in compiled code too. `make` is compiled after 100 calls.
class Num {
    public int v;
    public constructor(int v) { this.v = v; }
}

function make(): bool {
    Num[][] g = new Num[2][3];
    return g isClassOf Num[][];
}

int hits = 0;
for (int r = 0; r < 300; r = r + 1) {
    if (make()) { hits = hits + 1; }
}
print(hits);

// Expected output:
// 300

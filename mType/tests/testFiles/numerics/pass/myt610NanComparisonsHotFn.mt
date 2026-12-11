// MYT-610: comparisons with NaN in JIT-compiled code follow IEEE 754, as in
// the interpreter: <, <=, >, >= and == are false, and != is true. The JIT
// used ucomisd + setb/setbe/sete/setne, which report true for an unordered
// pair on <, <=, == and false on !=, so a hot `nan < 1.0` counted 2500 of
// 3000 iterations. Each `counts` loop is OSR-compiled at back-edge 500;
// `lt` is function-compiled after 100 calls. NaN is inf - inf, with inf
// from repeated squaring (exponent literals are not supported).
function makeNan(): float {
    float big = 1000000.0;
    for (int i = 0; i < 10; i++) {
        big = big * big;
    }
    return big - big;
}

function counts(float a, float b): string {
    int lt = 0;
    int le = 0;
    int gt = 0;
    int ge = 0;
    int eq = 0;
    int ne = 0;
    for (int k = 0; k < 3000; k = k + 1) {
        if (a < b) { lt = lt + 1; }
        if (a <= b) { le = le + 1; }
        if (a > b) { gt = gt + 1; }
        if (a >= b) { ge = ge + 1; }
        if (a == b) { eq = eq + 1; }
        if (a != b) { ne = ne + 1; }
    }
    return "" + lt + " " + le + " " + gt + " " + ge + " " + eq + " " + ne;
}

function lt(float a, float b): bool {
    return a < b;
}

float nan = makeNan();
print(counts(nan, 1.0));
print(counts(1.0, nan));
print(counts(nan, nan));
print(counts(1.0, 2.0));
print(counts(2.0, 2.0));
int hits = 0;
for (int r = 0; r < 3000; r = r + 1) {
    if (lt(nan, 1.0)) { hits = hits + 1; }
    if (lt(1.0, nan)) { hits = hits + 1; }
}
print(hits);

// Expected output:
// 0 0 0 0 0 3000
// 0 0 0 0 0 3000
// 0 0 0 0 0 3000
// 3000 3000 0 0 0 3000
// 0 3000 0 3000 3000 0
// 0

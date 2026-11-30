// MYT-600: hot-loop variant. Once the static method is JIT-compiled,
// `isClassOf T` goes through jit_instanceof_typeparam, which returned 0 for
// every array value; the interpreter answered correctly, so the JIT and
// --no-jit runs disagreed.

class Num {
    public int v;
    public constructor(int v) { this.v = v; }
}

class Tag {
    public constructor() {}
}

class Check {
    public static function <T> isT(Object o): bool {
        return o isClassOf T;
    }
}

Num[] a = new Num[1];
int[] xs = new int[2];
Tag[] tags = new Tag[1];
int numHits = 0;
int intHits = 0;
int wrongHits = 0;
for (int r = 0; r < 3000; r = r + 1) {
    if (Check::isT<Num[]>(a)) { numHits = numHits + 1; }
    if (Check::isT<int[]>(xs)) { intHits = intHits + 1; }
    if (Check::isT<Num[]>(tags)) { wrongHits = wrongHits + 1; }
}
print(numHits);
print(intHits);
print(wrongHits);

// Expected output:
// 3000
// 3000
// 0

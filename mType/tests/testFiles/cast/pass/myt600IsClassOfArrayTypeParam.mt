// MYT-600: `isClassOf T` with T bound to an array type by an explicit type
// argument (`<Num[]>`, `<int[]>`), in a static method and a free function.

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

function <T> isTf(Object o): bool {
    return o isClassOf T;
}

Num[] a = new Num[1];
int[] xs = new int[2];
Tag[] tags = new Tag[1];
print(Check::isT<Num[]>(a));
print(Check::isT<Num[]>(tags));
print(Check::isT<int[]>(xs));
print(Check::isT<int[]>(a));
print(isTf<Num[]>(a));
print(isTf<Num[]>(tags));

// Expected output:
// true
// false
// true
// false
// true
// false

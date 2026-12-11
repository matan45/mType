// MYT-599: `new Bx<Num[]>(...)` dropped the `[]` from its type argument.
// ParserUtils::parseNestedGenericExpression skipped `[` and `]`, so the object
// was typed `Bx<Num>` and the constructor check failed with "expects Num but
// got Num[]". The return case also failed: any type name containing `[]`
// anywhere (`Bx<Num[]>`) was classified as an array, giving "Return type
// mismatch: expected Bx<Num[]> but got object".

class Num {
    public int v;
    public constructor(int v) { this.v = v; }
}

class Bx<T> {
    private T v;
    public constructor(T v) { this.v = v; }
    public function get(): T { return this.v; }
}

function mk(): Bx<Num[]> {
    Num[] a = new Num[1];
    return new Bx<Num[]>(a);
}

Num[] a = new Num[2];
Bx<Num[]> b = new Bx<Num[]>(a);
Num[] got = b.get();
print(got.length);
Num[] made = mk().get();
print(made.length);

// Expected output:
// 2
// 1

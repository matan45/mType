// MYT-599: the generic-argument parser behind `new` also reads `implements`
// lists, so `implements Source<Num[]>` used to become `Source<Num>` and the
// implements-check expected `take(): Num`. The array suffix is kept now.

class Num {
    public int v;
    public constructor(int v) { this.v = v; }
}

interface Source<T> {
    function take(): T;
}

class Batch implements Source<Num[]> {
    private Num[] items;
    public constructor(Num[] items) { this.items = items; }
    public function take(): Num[] { return this.items; }
}

Num[] a = [new Num(4), new Num(5)];
Source<Num[]> src = new Batch(a);
Num[] got = src.take();
print(got.length);
print(got[0].v);

// Expected output:
// 2
// 4

// MYT-599: `new Bx<Num[]>(...)` passed straight into a parameter declared
// `Bx<Num[]>`, both to a global function and to an instance method.

class Num {
    public int v;
    public constructor(int v) { this.v = v; }
}

class Bx<T> {
    private T v;
    public constructor(T v) { this.v = v; }
    public function get(): T { return this.v; }
}

function count(Bx<Num[]> b): int {
    Num[] items = b.get();
    return items.length;
}

class Summer {
    public constructor() {}
    public function total(Bx<Num[]> b): int {
        Num[] items = b.get();
        int sum = 0;
        for (int i = 0; i < items.length; i = i + 1) {
            sum = sum + items[i].v;
        }
        return sum;
    }
}

Num[] a = [new Num(3), new Num(4)];
print(count(new Bx<Num[]>(a)));
Summer s = new Summer();
print(s.total(new Bx<Num[]>(a)));

// Expected output:
// 2
// 7

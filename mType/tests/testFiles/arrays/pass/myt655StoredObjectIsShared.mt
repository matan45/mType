// MYT-655: an array of 16+ holds the stored object itself. It used to copy the
// fields on a store and build a new object on every read, so writes through
// the array, a variable, an argument or a method call did not meet.
class Counter {
    public int v;
    public constructor(int v) { this.v = v; }
    public function inc(): void { this.v = this.v + 1; }
}

function touch(Counter c): void { c.v = 50; }

function run(int n): void {
    Counter[] a = new Counter[n];
    Counter x = new Counter(1);
    a[0] = x;
    x.v = 9;
    print("through the variable: " + a[0].v);
    a[0].v = 20;
    print("through the array: " + x.v);
    touch(a[0]);
    print("through an argument: " + x.v);
    a[0].inc();
    print("through a method: " + x.v);
    a[1] = x;
    a[1].v = 7;
    print("two slots: " + a[0].v);
    print("same object: " + (a[0] == a[1]));
}

print("size 4");
run(4);
print("size 16");
run(16);

// Expected output:
// size 4
// through the variable: 9
// through the array: 20
// through an argument: 50
// through a method: 51
// two slots: 7
// same object: true
// size 16
// through the variable: 9
// through the array: 20
// through an argument: 50
// through a method: 51
// two slots: 7
// same object: true

// MYT-600: in a declared type `Bx<Bx<Num>>[]`, the `[]` after the split `>>`
// belongs to the outer `Bx`. TypeParser used to attach it to the inner list
// (`Bx<Bx<Num>[]>`), so the array declaration was typed as an object.

class Num {
    public int v;
    public constructor(int v) { this.v = v; }
}

class Bx<T> {
    private T v;
    public constructor(T v) { this.v = v; }
    public function get(): T { return this.v; }
    public function put(T v): void { this.v = v; }
}

Bx<Bx<Num>>[] arr = new Bx<Bx<Num>>[2];
arr[0] = new Bx<Bx<Num>>(new Bx<Num>(new Num(7)));
print(arr[0].get().get().v);
print(arr.length);

// Expected output:
// 7
// 2

// MYT-611: an object built as `new Box<T>(...)` inside generic code can be
// stored into a `Box<Num>[]`. Its recorded type argument is the parameter's
// name, which proves no mismatch (the rule casts use). The interpreter used
// to reject the store ("cannot assign Box<T> to array of type Box<Num>[]")
// and JIT-compiled code did not check at all.
class Num { public int n; public constructor(int n) { this.n = n; } }

class Box<T> {
    public T item;
    public constructor(T item) { this.item = item; }
}

function <T> make(T v): Box<T> {
    return new Box<T>(v);
}

function put(Box<Num>[] a, int i, Box<Num> b): int {
    a[i] = b;
    return a[i].item.n;
}

Box<Num>[] arr = new Box<Num>[2];
Box<Num> direct = new Box<Num>(new Num(1));
int t = 0;
for (int i = 0; i < 300; i = i + 1) {
    t = t + put(arr, 0, direct);
}
print(t);
Box<Num> made = make<Num>(new Num(9));
print(put(arr, 1, made));

// Expected output:
// 300
// 9

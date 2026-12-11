// MYT-599: inside a generic function, `new Bx<T[]>(items)` keeps the array
// suffix on the type parameter, and the declared return type `Bx<T[]>` (which
// contains `[]` only inside its type arguments) is an object, not an array.

class Num {
    public int v;
    public constructor(int v) { this.v = v; }
}

class Bx<T> {
    private T v;
    public constructor(T v) { this.v = v; }
    public function get(): T { return this.v; }
}

function <T> wrapAll(T[] items): Bx<T[]> {
    return new Bx<T[]>(items);
}

// Explicit type argument. (Inferring T from a `T[]` parameter works since
// MYT-600; see myt600InferFromArrayParam / myt600InferArrayInsideGeneric.)
Num[] a = [new Num(5), new Num(6)];
Bx<Num[]> b = wrapAll<Num>(a);
Num[] items = b.get();
print(items.length);
print(items[1].v);

// Expected output:
// 2
// 6

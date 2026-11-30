// MYT-599: returning a `Bx<Num[]>` that comes from a function call, a method
// call or a field. The return check compares the declared return type with the
// type inferred for the expression; both sides must agree that `Bx<Num[]>` is
// an object (only a trailing `[]` makes an array), or the check fails with
// "expected Bx<Num[]> but got array".

class Num {
    public int v;
    public constructor(int v) { this.v = v; }
}

class Bx<T> {
    private T v;
    public constructor(T v) { this.v = v; }
    public function get(): T { return this.v; }
}

class Shelf {
    public Bx<Num[]> box;
    public constructor(Bx<Num[]> box) { this.box = box; }
    public function getBox(): Bx<Num[]> { return this.box; }
}

function mk(int n): Bx<Num[]> {
    Num[] a = new Num[n];
    return new Bx<Num[]>(a);
}

function viaCall(): Bx<Num[]> {
    return mk(2);
}

function viaMethod(Shelf s): Bx<Num[]> {
    return s.getBox();
}

function viaField(Shelf s): Bx<Num[]> {
    return s.box;
}

Shelf s = new Shelf(mk(3));
Num[] fromCall = viaCall().get();
Num[] fromMethod = viaMethod(s).get();
Num[] fromField = viaField(s).get();
print(fromCall.length);
print(fromMethod.length);
print(fromField.length);

// Expected output:
// 2
// 3
// 3

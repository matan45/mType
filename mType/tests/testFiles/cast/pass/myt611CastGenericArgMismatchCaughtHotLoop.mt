// MYT-611: the type-argument check of a class-target cast in JIT-compiled
// code. `asNumBox` is compiled after 100 calls; every third call passes a
// Box<Tag>, which fails as in the interpreter.
import * from "../../lib/exceptions/Exception.mt";

class Num { public int n; public constructor(int n) { this.n = n; } }
class Tag { public constructor() {} }

class Box<T> {
    public T item;
    public constructor(T item) { this.item = item; }
}

function asNumBox(Object o): Box<Num> {
    return (Box<Num>) o;
}

Object nums = new Box<Num>(new Num(2));
Object tags = new Box<Tag>(new Tag());
int total = 0;
int failed = 0;
string last = "";
for (int r = 0; r < 3000; r = r + 1) {
    Object o = nums;
    if (r % 3 == 0) { o = tags; }
    try {
        total = total + asNumBox(o).item.n;
    } catch (Exception e) {
        failed = failed + 1;
        last = e.getMessage();
    }
}
print(total);
print(failed);
print(last);

// Expected output:
// 4000
// 1000
// Cannot cast Box<Tag> to Box<Num>: incompatible types in inheritance hierarchy

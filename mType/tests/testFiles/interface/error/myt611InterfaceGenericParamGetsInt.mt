// MYT-611: a parameter typed by the interface's type parameter is checked
// with the receiver's type argument: `accept(T v)` on a Consumer<Num> takes a
// Num. This used to compile and fail at run time inside the implementation
// ("cannot find field 'n' on class 'Int'").
class Num { public int n; public constructor(int n) { this.n = n; } }
class Tag { public constructor() {} }

interface Consumer<T> { function accept(T v): void; }

class NumPrinter implements Consumer<Num> {
    public constructor() {}
    public function accept(Num v): void { print(v.n); }
}

Consumer<Num> c = new NumPrinter();
c.accept(5);

// MYT-611: an int is not an Object, also through an interface. A call through
// an interface was not checked against the interface's signature at all, so
// `s.take(5)` compiled while the same call on a function or a class method
// was rejected.
interface Sink { function take(Object o): void; }

class Printer implements Sink {
    public constructor() {}
    public function take(Object o): void { print("took"); }
}

Sink s = new Printer();
s.take(5);

// MYT-630 item 1: type arguments bind by position, so an implementation must
// declare as many method type parameters as the interface method.
interface Checker {
    function <T> isA(Object value): bool;
}
class TwoParams implements Checker {
    public constructor() { }
    public function <A, B> isA(Object value): bool { return value isClassOf A; }
}

Checker c = new TwoParams();
print(c.isA<Object>(new TwoParams()));

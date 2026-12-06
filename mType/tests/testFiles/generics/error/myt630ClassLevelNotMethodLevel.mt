// MYT-630 item 1: matching by position does not confuse a class type
// parameter with a method one. The interface's parameter is the method's own
// `T`; this `map` takes the class's `T` and declares `A`, which it never uses,
// so it does not implement the interface method. Shown in the
// implementation's names, the interface requires 'A'.
interface Mapper {
    function <T> map(T x): T;
}
class Wrapper<T> implements Mapper {
    public constructor() { }
    public function <A> map(T x): T { return x; }
}

Mapper m = new Wrapper<Object>();

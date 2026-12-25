// Values whose static type the compiler does not know. `keep(a).as(new Same<T>())`
// calls a generic method of an interface without its type argument, which is not
// inferred, so the type of `.get()` on the result is open, as behind
// `stream.map(...)`. An operator on such a value is checked when it runs, on
// what the boxes hold (MYT-755 refuses `+` on an Object and on a T).
interface Change<A, R> { function run(A a): R; }

class Same<T> implements Change<T, T> {
    public constructor() {}
    @Override
    public function run(T a): T { return a; }
}

interface Held<T> {
    function get(): T;
    function <R> as(Change<T, R> change): Held<R>;
}

class Holder<T> implements Held<T> {
    private T item;
    public constructor(T item) { this.item = item; }
    @Override
    public function get(): T { return this.item; }
    @Override
    public function <R> as(Change<T, R> change): Held<R> { return new Holder<R>(change.run(this.item)); }
}

function <T> keep(T item): Held<T> { return new Holder<T>(item); }

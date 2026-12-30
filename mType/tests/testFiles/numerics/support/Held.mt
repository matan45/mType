// Values whose static type the compiler does not know. Nothing but a lambda names
// the `R` of `keep(a).as(x -> x)`, called on an interface, so it is not inferred
// and the type of `.get()` on the result is open, as behind
// `stream.map(...)`. An operator on such a value is checked when it runs, on
// what the boxes hold (MYT-755 refuses `+` on an Object and on a T).
interface Change<A, R> { function run(A a): R; }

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

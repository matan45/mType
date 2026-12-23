// Only the parameter's own bounds count.
interface Named { function name(): string; }
class Other { }
class Crate<T extends Named> {
    public T item;
    public constructor(T item) { this.item = item; }
    public function wrong(): Other { Other o = this.item; return o; }
}

// MYT-734: on a type parameter, equals is Object's.
class Holder<T> {
    public T item;
    public constructor(T item) { this.item = item; }
    public function isThree(): bool { return this.item.equals(3); }
}

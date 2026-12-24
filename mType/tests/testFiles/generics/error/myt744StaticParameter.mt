// MYT-744: nothing would bind the type parameter.
class Box<T> {
    public constructor() { }
    public static function wrap(T value): void { }
}

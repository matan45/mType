// MYT-744: nothing would bind the type parameter.
class Box<T> {
    public constructor() { }
    public static function make(): Box<T> { return new Box<T>(); }
}

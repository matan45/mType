// MYT-744: nothing would bind the type parameter.
class Box<T> {
    public T? value;
    public constructor() { }
}
class IntBox extends Box {
    public constructor() { }
}

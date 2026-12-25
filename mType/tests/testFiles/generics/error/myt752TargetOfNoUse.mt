// MYT-752: a target that says nothing about the type parameter.
class Box<T> { public T? item; public constructor(T? item) { this.item = item; } }
function <T> empty(): Box<T> { return new Box<T>(null); }
class Holder { public Object? held; public constructor() { this.held = empty(); } }

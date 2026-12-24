class Box<T> { public T? value; }
class Crate extends Box<Object, Object> { }
print("unreachable");

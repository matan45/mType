// MYT-740: the number of type arguments is checked wherever a type is written.
class Box<T> { public T? value; }
Box<Box<Object>, Object>? box = null;
print("unreachable");

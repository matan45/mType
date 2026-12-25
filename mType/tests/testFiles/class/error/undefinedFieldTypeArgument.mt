// MYT-748 error: a type argument of a field's type has to exist.
class Box<T> {
    public T? value;
    public constructor() { }
}

class Holder {
    public Box<Missing>? box;
    public constructor() { }
}

print(new Holder().box == null);

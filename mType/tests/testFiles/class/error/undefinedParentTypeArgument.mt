// MYT-748 error: a type argument of the parent class has to exist.
class Box<T> {
    public T? value;
    public constructor() { }
}

class Special extends Box<Missing> {
    public constructor() : super() { }
}

print("no box made");

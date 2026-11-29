// MYT-594: an inherited method must be public to implement an interface method,
// just like a method the class declares itself. Base's size() is private, so
// Sub cannot use it to satisfy Sized.

interface Sized {
    function size(): int;
}

class Base {
    public constructor() {}
    private function size(): int { return 1; }
}

class Sub extends Base implements Sized {
    public constructor() : super() {}
}

print("unreachable");

// Expected error: Method 'size' in class 'Sub' must be public when implementing interface 'Sized'

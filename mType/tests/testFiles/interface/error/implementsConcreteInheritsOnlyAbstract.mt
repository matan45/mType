// MYT-594: an inherited ABSTRACT method does not implement anything for a
// concrete class. Leaf is concrete, and its only size() is the abstract one on
// Base. The abstract-method check reports it before the implements-check, also
// when Leaf is declared before Mid and Base (MYT-742).

interface Sized {
    function size(): int;
}

class Leaf extends Mid implements Sized {
    public constructor() : super() {}
}

abstract class Mid extends Base {
    public constructor() : super() {}
}

abstract class Base {
    public constructor() {}
    public abstract function size(): int;
}

print("unreachable");

// Expected error: Concrete class 'Leaf' must implement all abstract methods: size

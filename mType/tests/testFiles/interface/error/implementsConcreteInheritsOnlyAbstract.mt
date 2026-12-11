// MYT-594: an inherited ABSTRACT method does not implement anything for a
// concrete class. Leaf is concrete, and its only size() is the abstract one on
// Base. Leaf is declared before Mid and Base, so when Leaf is linked its chain
// stops at Mid, and the abstract-method check at link time does not see
// Base.size(). The implements-check runs after all linking and reports it.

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

// Expected error: Class 'Leaf' must implement method 'size' from interface 'Sized'

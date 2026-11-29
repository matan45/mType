// MYT-594: an inherited method only satisfies the interface if its signature
// matches. Sub inherits size(): string from Base, but Sized requires
// size(): int, so the check reports a return-type mismatch and names the class
// the method was inherited from.

interface Sized {
    function size(): int;
}

class Base {
    public constructor() {}
    public function size(): string { return "big"; }
}

class Sub extends Base implements Sized {
    public constructor() : super() {}
}

print("unreachable");

// Expected error: Method 'size' in class 'Sub' has return type 'string' but interface 'Sized' requires 'int' (inherited from 'Base')

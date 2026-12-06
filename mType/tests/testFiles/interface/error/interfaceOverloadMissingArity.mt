// MYT-581 AC1: the class declares overloads of `put`, but none with the two
// parameters the interface requires. The error names the missing arity.

interface Acc {
    function put(int a): void;
    function put(int a, int b): void;
}

class Partial implements Acc {
    public constructor() { }
    public function put(int a): void { }
    public function put(int a, int b, int c): void { }
}

print("unreachable");

// Expected error: Class 'Partial' has no overload of method 'put' with 2 parameters, which interface 'Acc' requires

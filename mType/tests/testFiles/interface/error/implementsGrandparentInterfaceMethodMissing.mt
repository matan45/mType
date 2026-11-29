// MYT-595: the implements-check walks the WHOLE `extends` closure of the
// interface, not just one level. X implements C, C extends B, B extends A.
// X provides b() and c() but not A's a(), so it is rejected at compile time.
// The message names the declaring interface and the one X implements directly.

interface A {
    function a(): int;
}

interface B extends A {
    function b(): int;
}

interface C extends B {
    function c(): int;
}

class X implements C {
    public constructor() {}
    public function b(): int { return 2; }
    public function c(): int { return 3; }
}

print("unreachable");

// Expected error: Class 'X' must implement method 'a' from interface 'A' (via 'C')

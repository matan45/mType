// MYT-594: the implementing class is declared BEFORE its parent and
// grandparent. Classes are linked in source order, so when Leaf is linked, Mid
// is not linked to Base yet. The implements-check runs after ALL classes are
// linked, so it sees the whole chain and finds greet() on Base.

interface Greeter {
    function greet(): string;
    function name(): string;
}

class Leaf extends Mid implements Greeter {
    public constructor() : super() {}
    public function name(): string { return "leaf"; }
}

class Mid extends Base {
    public constructor() : super() {}
}

class Base {
    public constructor() {}
    public function greet(): string { return "hello"; }
}

Greeter g = new Leaf();
print(g.greet());
print(g.name());

// Expected output:
// hello
// leaf

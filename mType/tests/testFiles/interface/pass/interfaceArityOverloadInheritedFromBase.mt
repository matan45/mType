// MYT-581: one overload comes from a base class, the other is declared by the
// implementing class. The implements-check matches each interface signature
// by name plus arity along the class chain.

interface Shape {
    function area(): int;
    function area(int scale): int;
}

class Square {
    protected int side;
    public constructor(int side) { this.side = side; }
    public function area(): int { return this.side * this.side; }
}

class ScaledSquare extends Square implements Shape {
    public constructor(int side) : super(side) { }
    public function area(int scale): int { return this.side * this.side * scale; }
}

Shape s = new ScaledSquare(3);
print(s.area());
print(s.area(2));

// Expected output:
// 9
// 18

// MYT-623: a protected method that a subclass overrides is callable from the
// base class that declares it (the template-method pattern). The run-time
// access check looked at the override's class, which the caller is an
// ancestor of and not a subclass, so `this.side()` in Shape failed with
// "Cannot access protected method 'side' of class 'Square' from class 'Shape'".

abstract class Shape {
    protected abstract function name(): string;
    protected function side(): int { return 1; }
    public function describe(): string { return this.name() + " " + this.area(); }
    public function area(): int { return this.side() * this.side(); }
}

class Square extends Shape {
    private int edge;
    public constructor(int edge) { this.edge = edge; }
    protected function name(): string { return "square"; }
    protected function side(): int { return this.edge; }
}

// Inherits side() from Shape: the base's own method, not an override.
class Dot extends Shape {
    protected function name(): string { return "dot"; }
}

// Three levels: Square's inherited describe() reaches the leaf's override.
class Tile extends Square {
    public constructor() : super(3) { }
    protected function name(): string { return "tile"; }
}

print(new Square(4).describe());
print(new Dot().describe());
print(new Tile().describe());

// Through a base-typed receiver, often enough to compile area().
Shape[] shapes = [new Square(2), new Dot(), new Tile()];
int total = 0;
for (int i = 0; i < 3000; i++) {
    total = total + shapes[i % 3].area();
}
print(total);

// Expected output:
// square 16
// dot 1
// tile 9
// 14000

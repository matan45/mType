// One element fits no overload: a literal is no Shape[] because its first
// element is a Shape.
interface Shape { function area(): int; }
class Circle implements Shape { public constructor() { } public function area(): int { return 3; } }
class Pet { public constructor() { } }
class Canvas {
    public constructor() { }
    public function draw(Shape shape): string { return "shape"; }
    public function draw(Shape[] shapes): string { return "shapes"; }
}

print(new Canvas().draw([new Circle(), new Pet()]));

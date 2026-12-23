// The second build: Shape and Square keep their names, not their members.
interface Shape {
    function area(int scale): int;
    function name(): string;
}

class Square implements Shape {
    public constructor() { }
    public function area(int scale): int { return 2 * scale; }
    public function name(): string { return "Square"; }
}

function describe(): string {
    Shape shape = new Square();
    return "second build " + shape.name() + " " + shape.area(3);
}

print(describe());

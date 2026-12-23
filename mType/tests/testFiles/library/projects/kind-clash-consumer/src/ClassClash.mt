// MYT-718: Shape is an interface in KindLib.
class Shape {
    public constructor() { }
    public function area(): int { return 4; }
}

class App {
    public static function main(): void { print(new Shape().area()); }
}

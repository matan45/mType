// MYT-651: @Override on an interface method redeclares a method of an
// interface it extends, directly or through another interface.
interface Shape {
    function area(): int;
    function name(): string;
}

interface Square extends Shape {
    @Override
    function area(): int;
}

interface UnitSquare extends Square {
    @Override
    function name(): string;
}

class Unit implements UnitSquare {
    public function area(): int { return 1; }
    public function name(): string { return "unit"; }
}

UnitSquare u = new Unit();
print(u.name() + " " + u.area());

// Expected output:
// unit 1

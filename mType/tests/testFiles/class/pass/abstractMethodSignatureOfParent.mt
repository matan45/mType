// An abstract overload is chosen by its parameter type too, beside one with a
// body and as many parameters.
abstract class Base {
    public constructor() { }
    public function put(string s): string { return "base " + s; }
}
abstract class Shelf extends Base {
    public constructor() : super() { }
    @Override
    public function put(string s): string { return "shelf " + s; }
    public abstract function put(float f): string;
    public function both(): string { return put(3) + ", " + put("a"); }
}
class Oak extends Shelf {
    public constructor() : super() { }
    @Override
    public function put(float f): string { return "oak " + (f / 2); }
}

print(new Oak().both());
Shelf shelf = new Oak();
print(shelf.put(5) + ", " + shelf.put("b"));

// Expected output:
// oak 1.5, shelf a
// oak 2.5, shelf b

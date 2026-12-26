// A `T` for a parameter `T?` of an overloaded method, in generic code.
class Part { public constructor() { } }
class Wheel extends Part { public constructor() : super() { } }

class Rack<T> {
    public string made;
    public constructor() { this.made = "empty"; }
    public constructor(T? item, float factor) { this.made = "made with " + factor / 2; }
    public constructor(T? item, T other) { this.made = "made of two"; }

    public function put(T? item, float factor): string { return "factor " + factor / 2; }
    public function put(T? item, T other): string { return "other"; }
    public static function <U> hang(U? item, float factor): string { return "hung " + factor / 2; }
    public static function <U> hang(U? item, U other): string { return "hung two"; }

    // The class's own T.
    public function own(T item, T? none): string {
        return this.put(item, 3) + ", " + put(item, item) + ", " + this.put(none, 3) + ", " + put(none, item);
    }
}
class WideRack<E> extends Rack<E> {
    public constructor(E item) : super(item, 3) { }
    public function twice(E item): string { return put(item, 3) + ", " + super.put(item, item); }
}
class PartRack<P extends Part> extends Rack<P> {
    public constructor() : super() { }
    public function bounded(P item): string { return put(item, 3) + ", " + put(item, item); }
}

function <T> other(Rack<T> rack, T item): string { return rack.put(item, 3) + ", " + rack.put(item, item); }
function <T> hung(T item): string { return Rack::hang<T>(item, 3) + ", " + Rack::hang<T>(item, item); }
function <T> made(T item): string { return new Rack<T>(item, 3).made + ", " + new Rack<T>(item, item).made; }

print(new Rack<Part>().own(new Wheel(), null));
WideRack<Part> wide = new WideRack<Part>(new Part());
print(wide.made + ", " + wide.twice(new Wheel()));
print(new PartRack<Wheel>().bounded(new Wheel()));
print(other(new Rack<Part>(), new Part()));
print(hung(new Part()));
print(made(new Part()));

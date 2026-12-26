// Overloads that differ in a `?` inside a type argument, beside a parameter
// that takes null: the call runs the one it was compiled for.
class Part { public constructor() { } }
class Crate<T> { public constructor() { } }

interface Packer { function pack(Part? part, Crate<Part?> crate): string; }

class Shop {
    public string made;
    public constructor() { this.made = "nothing"; }
    public constructor(Part? part, Crate<Part> crate) { this.made = "made full"; }
    public constructor(Part? part, Crate<Part?> crate) { this.made = "made open"; }

    public function pack(Part? part, Crate<Part> crate): string { return "full"; }
    public function pack(Part? part, Crate<Part?> crate): string { return "open"; }
    // Declared the other way round.
    public function load(Part? part, Crate<Part?> crate): string { return "open"; }
    public function load(Part? part, Crate<Part> crate): string { return "full"; }
    public static function ship(Part? part, Crate<Part> crate): string { return "full"; }
    public static function ship(Part? part, Crate<Part?> crate): string { return "open"; }
}
class Stall extends Shop implements Packer {
    public constructor() : super() { }
    @Override public function pack(Part? part, Crate<Part?> crate): string { return "stall " + super.pack(part, crate); }
}
// Each of two abstract methods has its own body, and its own return type.
abstract class Meter {
    public constructor() { }
    public abstract function read(Crate<Part> crate): string;
    public abstract function read(Crate<Part?> crate): int;
}
class OwnMeter extends Meter {
    public constructor() : super() { }
    @Override public function read(Crate<Part> crate): string { return "full"; }
    @Override public function read(Crate<Part?> crate): int { return 7; }
}
class LateMeter extends OwnMeter {
    public constructor() : super() { }
    @Override public function read(Crate<Part?> crate): int { return 8; }
}
// `T` is `Part?` in the subclass: put(Crate<T>) is not the method it overrides.
class Bag<T> {
    public constructor() { }
    public function put(Crate<T> crate): string { return "T"; }
    public function put(Crate<Part> crate): string { return "Part"; }
}
class OwnBag extends Bag<Part?> {
    public constructor() : super() { }
    @Override public function put(Crate<Part> crate): string { return "own Part"; }
}
function weigh(Part? part, Crate<Part> crate): string { return "full"; }
function weigh(Part? part, Crate<Part?> crate): string { return "open"; }

Part? none = null;
Crate<Part> full = new Crate<Part>();
Crate<Part?> open = new Crate<Part?>();

Shop shop = new Shop();
print(shop.pack(none, full) + ", " + shop.pack(none, open) + ", " + shop.pack(new Part(), open));
print(shop.load(none, full) + ", " + shop.load(none, open));
print(Shop::ship(null, full) + ", " + Shop::ship(null, open));
print(weigh(null, full) + ", " + weigh(null, open));
print(new Shop(none, full).made + ", " + new Shop(none, open).made);

Shop stall = new Stall();
Packer packer = new Stall();
print(stall.pack(none, full) + ", " + stall.pack(none, open) + ", " + packer.pack(none, open));

Meter meter = new LateMeter();
print(meter.read(full) + ", " + (meter.read(open) + 1) + ", " + new OwnMeter().read(open));
Bag<Part?> bag = new OwnBag();
print(bag.put(full) + ", " + bag.put(open));

int right = 0;
for (int i = 0; i < 3000; i++) {
    if (stall.pack(none, open) == "stall open" && stall.pack(none, full) == "full" && packer.pack(null, open) == "stall open") { right++; }
}
print(right);

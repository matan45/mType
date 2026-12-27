// MYT-750: the calls of nullable-lib, whose parameters take null. The same
// program is compiled with the library's source in one file too.
import lib "NullableLib";
import * from "../../../../lib/primitives/Bool.mt";
import * from "../../../../lib/primitives/Float.mt";
import * from "../../../../lib/primitives/String.mt";
import * from "../../../../lib/reflect/Class.mt";
import * from "../../../../lib/reflect/Method.mt";

class Stall extends Shop {
    public constructor(Part? part) : super(part, 3) { }
    public constructor(Part?[] parts) : super(parts) { }
    public constructor(Crate<Part?> crate) : super(crate, 3, 1) { }
    @Override public function price(Part? part, float factor): string { return "stall " + super.price(part, factor); }
    // One signature with the parent's second(Part?, Part), which it hides.
    public static function second(Part first, Part second): int { return 10 + second.size; }
}
class OwnPairs extends Pairs {
    public constructor() : super() { }
    @Override public function of(Part? part, Crate<Part?> crate): string { return "own " + super.of(part, crate); }
}
class OwnScale implements Scale {
    public constructor() { }
    public function measure(Part? part, float factor): string { return "own " + factor / 2; }
}

class OwnRack<E> extends Rack<E> {
    public constructor() : super() { }
    public function twice(E item): string { return put(item, 3) + " " + super.put(item, item); }
}

@EntryPoint
class App {
    public static function main(string[] args): void {
        Part? none = null;
        Part?[] parts = new Part?[2];
        Part[] unset = new Part[1];
        Crate<Part?> crate = new Crate<Part?>(null);
        print(Shop::weigh(none, 3) + ", " + Shop::weigh(null, 3) + ", " + Shop::weigh("a", 3) + ", " + Stall::weigh(parts[0], 3));
        print(Shop::isNone(none) + " " + Shop::isNone(unset[0]) + " " + Shop::isNone(new Part(1)) + " " + Shop::second(null, new Part(4)) + " " + (Shop::same(null) == null));
        print(Shop::all(parts, 3) + ", " + Shop::unpack(crate, 3) + ", " + Shop::unpack("a", 3));
        print(Shop::either<Part>(null, 3) + ", " + Shop::either<Part>(none, new Part(1)));
        print(new Shop(none, 3).made + ", " + new Shop("a", 3).made + ", " + new Shop(parts).made + ", " + new Shop(crate, 3, 1).made);
        print(new Stall(none).made + ", " + new Stall(parts).made + ", " + new Stall(crate).made);
        Shop shop = new Stall(none);
        print(shop.price(null, 3) + ", " + shop.price("a", 3) + ", " + shop.pack(crate, 3));
        print(new OwnScale().measure(none, 3) + ", " + measured(new OwnScale()) + ", " + measured(new LibScale()));
        print(half(none, 3) + ", " + half(null, 3) + ", " + half("a", 3) + ", " + open(crate, 3));
        print(Shop::risky(crate, 0) + " " + divided(crate, 0) + " " + divided(crate, 5));
        Part part = new Part(1);
        Crate<Part> full = new Crate<Part>(part);
        print(new Pairs().of(null, crate) + ", " + new Pairs().of(part, full) + ", " + new Pairs().of(none, crate));
        Pairs pairs = new OwnPairs();
        print(pairs.of(null, crate) + ", " + pairs.of(part, full) + ", " + new OwnPairs().of(null, full) + ", " + Stall::second(part, part));
        OwnRack<Part> rack = new OwnRack<Part>();
        print(rack.own(part) + ", " + rack.twice(part) + ", " + rack.put(none, 3) + ", " + rack.put(none, part));
        App::reflected(parts);
        print(App::count(parts, crate, 3000));
    }

    // An array for a `Part?[]`, by its name and through reflection.
    public static function reflected(Part?[] parts): void {
        Class shop = Class::forName("Shop");
        string all = "";
        string none = "";
        for (Method method : shop.getDeclaredMethods()) {
            if (method.getName() == "all") { all = method.invoke(null, [parts, new Float(3.0)]).toString(); }
            if (method.getName() == "isNone") { none = method.invoke(null, [null]).toString(); }
        }
        print(all + ", " + none);
    }

    public static function count(Part?[] parts, Crate<Part?> crate, int times): int {
        int right = 0;
        for (int i = 1; i <= times; i++) {
            if (Shop::weigh(parts[0], 3) == "part 1.5" && Shop::unpack(crate, 3) == "unpack 1.5" && open(crate, 3) == "open 1.5"
                && Shop::risky(crate, 0) == -1 && divided(crate, i) == 20 / i && new Shop(crate, 3, 1).made == "crate 2.5") { right++; }
        }
        return right;
    }
}

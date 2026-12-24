// A parameter `U? x` of a generic class takes what a `U x` takes, and null. In
// an overloaded method it took nothing.
import * from "../../lib/primitives/Int.mt";

class Apple { public constructor() { } }
class Shelf<U> {
    private int count;
    public constructor() { this.count = 0; }
    public function add(U? x): string { return x == null ? "none" : "one"; }
    public function add(int x): string { return "int " + x; }
    public function swap(Shelf<U>? other, U x): string { return other == null ? "no shelf" : "shelf"; }
    public function swap(int place, U x): string { return "place " + place; }
    public static function <T> of(T? x): string { return x == null ? "of none" : "of one"; }
    public static function <T> of(T? x, int count): string { return "of " + count; }
}
class Apples extends Shelf<Apple> { public constructor() : super() { } }
function <T> keep(T? x): string { return x == null ? "keep none" : "keep one"; }
function keep(int x): string { return "keep int"; }

Shelf<Apple> shelf = new Shelf<Apple>();
Apple? missing = null;
print(shelf.add(new Apple()) + ", " + shelf.add(missing) + ", " + shelf.add(null) + ", " + shelf.add(4));
Apples apples = new Apples();
print(apples.add(new Apple()) + ", " + apples.add(null) + ", " + apples.add(5));
print(shelf.swap(shelf, new Apple()) + ", " + shelf.swap(null, new Apple()) + ", " + shelf.swap(2, new Apple()));
print(Shelf::of<Apple>(new Apple()) + ", " + Shelf::of<Apple>(missing) + ", " + Shelf::of<Apple>(missing, 2));
print(keep(new Apple()) + ", " + keep(missing) + ", " + keep(6));
print(new Shelf<Int>().add(new Int(7)));

// Expected output:
// one, none, none, int 4
// one, none, int 5
// shelf, no shelf, place 2
// of one, of none, of 2
// keep one, keep none, keep int
// int 7

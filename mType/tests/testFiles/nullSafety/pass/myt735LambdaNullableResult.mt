// MYT-735: a lambda gives null where the method it stands for returns `?`.
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/collections/HashMap.mt";
import * from "../../lib/interfaces/Map.mt";
import * from "../../lib/functional/Function.mt";
import * from "../../lib/exceptions/Exception.mt";
class Apple {
    public int grams;
    public constructor(int grams) { this.grams = grams; }
}
interface Make { function make(): Apple; }
interface MaybeMake { function make(): Apple?; }
interface Run { function run(): void; }
interface Later { function run(): Promise<void>; }
class Finder {
    public static function find(Function<Int, Apple?> f): bool { return f.apply(1) == null; }
}

Apple? none = null;
MaybeMake a = () -> null;
MaybeMake b = () -> none;
MaybeMake c = () -> { if (none == null) { return null; } return new Apple(1); };
print(a.make() == null && b.make() == null && c.make() == null);
Make d = () -> none != null ? none : new Apple(2);
Make e = () -> { if (none == null) { return new Apple(3); } return none; };
Make f = () -> { while (true) { return new Apple(4); } };
Make g = () -> { throw new Exception("none"); };
print(d.make().grams + " " + e.make().grams + " " + f.make().grams);
try { g.make(); } catch (Exception x) { print(x.getMessage()); }
Run quiet = () -> { if (none == null) { return; } print("no"); };
quiet.run();
Later later = async () -> { print("later"); };
await later.run();
Function<Int, Apple?> find = i -> i.getValue() > 0 ? new Apple(i.getValue()) : null;
print(find.apply(0) == null);
print(Finder::find(i -> null));

Map<Int, Int> stock = new HashMap<Int, Int>();
stock.put(1, 5);
stock.computeIfPresent(1, (k, v) -> v.getValue() + 1);
print(stock.merge(1, 10, (x, y) -> x.getValue() + y.getValue()));
print(stock.merge(1, 0, (x, y) -> null) == null);
stock.put(2, 1);
print(stock.computeIfPresent(2, (k, v) -> null) == null);
print(stock.size());

// Expected output:
// true
// 2 3 4
// none
// later
// true
// true
// 16
// true
// true
// 0

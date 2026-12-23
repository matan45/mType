// A class whose fields are all ints has a generated equals(Object) that reads
// the other instance's fields. A value object, a box, an array or a lambda was
// read as an instance too: a wrong answer or a crash.
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/String.mt";

class Spot {
    public int x;
    public int y;
    constructor(int x, int y) { this.x = x; this.y = y; }
}
class Other {
    public int x;
    public int y;
    constructor(int x, int y) { this.x = x; this.y = y; }
}
value class Pair {
    public int x;
    public int y;
    constructor(int x, int y) { this.x = x; this.y = y; }
}
interface Act { function run(int n): int; }

function same(Spot spot, Object? other): bool { return spot.equals(other); }

Spot spot = new Spot(1, 2);
int[] numbers = [1, 2];
Act act = n -> n + 1;

print(same(spot, new Spot(1, 2)) + " " + same(spot, new Spot(1, 3)));
print(same(spot, new Pair(1, 2)));
print(same(spot, new Other(1, 2)));
print(same(spot, new Int(1)) + " " + same(spot, new String("1")));
print(same(spot, numbers) + " " + same(spot, act) + " " + same(spot, null));
print(new Spot(1, 2).equals(new Pair(1, 2)));
print(((Object) new Spot(3, 4)).equals(new Int(3)));

int hits = 0;
for (int i = 0; i < 3000; i++) {
    if (new Spot(1, i).equals(new Pair(1, i))) { hits = hits + 1; }
    if (same(spot, new Pair(1, 2))) { hits = hits + 1; }
    if (same(spot, numbers)) { hits = hits + 1; }
    if (same(spot, new Spot(1, 2))) { hits = hits + 1; }
}
print(hits);

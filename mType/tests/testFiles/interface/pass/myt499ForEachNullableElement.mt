// MYT-499: for-each over an Iterable<Apple?> keeps its element type. The loop
// variable is an Apple? too (MYT-735).
import * from "../../lib/Iterable.mt";
import * from "../../lib/Iterator.mt";
class Apple {
    public int grams;
    public constructor(int grams) { this.grams = grams; }
}
class OneIterator implements Iterator<Apple?> {
    private int left = 2;
    public function hasNext(): bool { return this.left > 0; }
    public function close(): void {}
    public function next(): Apple? {
        this.left = this.left - 1;
        return new Apple(this.left);
    }
}
class Basket implements Iterable<Apple?> {
    public function iterator(): Iterator<Apple?> { return new OneIterator(); }
    public function toArray(): Apple[] { return new Apple[0]; }
}

for (Apple? a : new Basket()) {
    if (a != null) { print(a.grams); }
}

// Expected output:
// 1
// 0

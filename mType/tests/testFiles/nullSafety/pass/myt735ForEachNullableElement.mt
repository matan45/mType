// MYT-735: the loop variable over nullable elements is nullable, and narrows.
import * from "../../lib/Iterable.mt";
import * from "../../lib/Iterator.mt";
import * from "../../lib/collections/ArrayList.mt";
import * from "../../lib/primitives/Int.mt";
class Apple {
    public int grams;
    public constructor(int grams) { this.grams = grams; }
}
class Gaps implements Iterator<Apple?> {
    private int left = 3;
    public constructor() {}
    public function hasNext(): bool { return this.left > 0; }
    public function close(): void {}
    public function next(): Apple? {
        this.left = this.left - 1;
        return this.left == 1 ? null : new Apple(this.left);
    }
}
class Basket implements Iterable<Apple?> {
    public constructor() {}
    public function iterator(): Iterator<Apple?> { return new Gaps(); }
    public function toArray(): Apple[] { return new Apple[0]; }
}
function <T> count(Iterable<T> items): int {
    int n = 0;
    for (T item : items) { n = n + 1; }
    return n;
}

int sum = 0;
int gaps = 0;
for (Apple? a : new Basket()) {
    if (a == null) { gaps = gaps + 1; continue; }
    Apple sure = a;
    sum = sum + sure.grams;
}
print(sum + " " + gaps);
print(count<Apple?>(new Basket()));
ArrayList<Apple> apples = new ArrayList<Apple>();
apples.add(new Apple(4));
for (Apple a : apples) { print(a.grams); }
for (Apple? a : apples) { print(a == null); }
Apple[] slots = [new Apple(6)];
for (Apple a : slots) { print(a.grams); }
for (int i : [1, 2]) { print(i); }

// Expected output:
// 2 1
// 3
// 4
// false
// 6
// 1
// 2

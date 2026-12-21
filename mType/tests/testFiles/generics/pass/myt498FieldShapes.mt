// MYT-498: inherited fields of a generic parent typed with its parameter in
// other shapes: an array of T, a nullable T, a list of T.
import * from "../../lib/collections/ArrayList.mt";

class Num {
    public int v;
    public constructor(int v) { this.v = v; }
}

class Store<T> {
    protected T[] items;
    protected T? spare;
    protected ArrayList<T> list;
    public constructor(T[] items) {
        this.items = items;
        this.spare = null;
        this.list = new ArrayList<T>();
    }
}

class NumStore extends Store<Num> {
    public constructor(Num[] items): super(items) {}
    public function sum(): int {
        int total = 0;
        for (int i = 0; i < items.length; i = i + 1) { total = total + items[i].v; }
        list.add(items[0]);
        spare = items[1];
        if (spare != null) {
            total = total + spare.v;
        }
        return total + list.size();
    }
}

Num[] nums = [new Num(1), new Num(2)];
print(new NumStore(nums).sum());

// Expected output:
// 6

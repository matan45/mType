// MYT-614 (item 1): for-each over sources typed by user interfaces that extend
// Iterable. Shelf<T> passes its own parameter on; Index<K, V> extends
// Iterable<V>, so its element type is its SECOND type argument, which the old
// "first type argument" rule got wrong.
import * from "../../lib/collections/ArrayList.mt";
import * from "../../lib/Iterable.mt";
import * from "../../lib/Iterator.mt";
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/String.mt";

interface Shelf<T> extends Iterable<T> {
    function put(T item): void;
}

interface Index<K, V> extends Iterable<V> {
    function record(K key, V value): void;
}

class ListShelf<T> implements Shelf<T> {
    private ArrayList<T> items;

    public constructor() {
        this.items = new ArrayList<T>();
    }

    public function put(T item): void {
        this.items.add(item);
    }

    public function iterator(): Iterator<T> {
        return this.items.iterator();
    }

    public function toArray(): T[] {
        return this.items.toArray();
    }
}

class ValueIndex<K, V> implements Index<K, V> {
    private ArrayList<V> values;

    public constructor() {
        this.values = new ArrayList<V>();
    }

    public function record(K key, V value): void {
        this.values.add(value);
    }

    public function iterator(): Iterator<V> {
        return this.values.iterator();
    }

    public function toArray(): V[] {
        return this.values.toArray();
    }
}

function main(): void {
    Shelf<Int> shelf = new ListShelf<Int>();
    shelf.put(4);
    shelf.put(5);
    int sum = 0;
    for (Int v : shelf) {
        sum = sum + v.getValue();
    }
    print("Shelf<Int> sum: " + sum);

    Index<String, Int> index = new ValueIndex<String, Int>();
    index.record(new String("a"), new Int(10));
    index.record(new String("b"), new Int(20));
    int total = 0;
    for (Int v : index) {
        total = total + v.getValue();
    }
    print("Index<String, Int> values: " + total);
}
main();

// Expected output:
// Shelf<Int> sum: 9
// Index<String, Int> values: 30

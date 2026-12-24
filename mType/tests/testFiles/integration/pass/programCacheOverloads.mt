// Overloads in a generic class and in its subclass, chosen by lambdas, boxes
// and the number of arguments, for instance and static methods.
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/String.mt";
import * from "../../lib/interfaces/Map.mt";
import * from "../../lib/collections/HashMap.mt";
import * from "../../lib/interfaces/MapEntry.mt";
import * from "../../lib/functional/Supplier.mt";
import * from "../../lib/functional/Consumer.mt";
import * from "../../lib/functional/BiConsumer.mt";

class Cache<K, V> {
    protected Map<K, V> data = new HashMap<K, V>();
    public function put(K key, V value): Cache<K, V> { this.data.put(key, value); return this; }
    public function put(MapEntry<K, V> entry): Cache<K, V> { return this.put(entry.getKey(), entry.getValue()); }
    public function get(K key): V? { return this.data.get(key); }
    public function get(K key, V other): V { return this.data.getOrDefault(key, other); }
    public function get(K key, Supplier<V> other): V {
        V? value = this.data.get(key);
        return value != null ? value : other.get();
    }
    public function each(BiConsumer<K, V> action): void { this.data.forEachEntry(action); }
    public function each(Consumer<K> action): void { for (K key : this.data) { action.accept(key); } }
}

class Counts extends Cache<String, Int> {
    public constructor() { }
    @Override
    public function get(String key): Int? { return super.get(key); }
    public function add(String key): int {
        Int count = this.get(key, 0);
        this.put(key, count + 1);
        return count.getValue();
    }
}

Cache<String, Int> cache = new Cache<String, Int>();
cache.put("a", 1).put(new MapEntry<String, Int>("b", 2));
print(cache.get("a"));
print(cache.get("none"));
print(cache.get("none", 9) + " " + cache.get("none", () -> 10) + " " + cache.get("a", () -> 10));
cache.each(key -> print(key));
cache.each((key, value) -> print(key + "=" + value));

Counts counts = new Counts();
counts.add("x");
counts.add("x");
print(counts.get("x"));
print(counts.add("x"));
Int? now = counts.get("x");
if (now != null) { print(now + 1); }

class Animal {
    public function who(int n): string { return "Animal int"; }
    public function who(string s): string { return "Animal string"; }
    public static function make(int n): Animal { return new Animal(); }
    public static function make(string s): Animal? { return null; }
}
class Bird extends Animal {
    @Override
    public function who(int n): string { return "Bird int"; }
}
Bird bird = new Bird();
Animal animal = bird;
print(bird.who(1) + ", " + bird.who("s") + ", " + animal.who(1) + ", " + animal.who("s"));
print(Animal::make("x") == null);
print(Animal::make(1).who(2) + ", " + Bird::make(1).who(2));

// Expected output:
// 1
// null
// 9 10 1
// b
// a
// b=2
// a=1
// 2
// 2
// 4
// Bird int, Animal string, Bird int, Animal string
// true
// Animal int, Animal int

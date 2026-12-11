/**
 * Collectors (MYT-578): ready-made Collector instances for Stream.collect.
 * Each call returns a NEW single-use collector.
 *
 * Through a Stream<T>-typed receiver the result type is not inferred (it is
 * erased), so write the target type on the variable:
 *   List<Int> evens = xs.stream().filter(x -> x.getValue() % 2 == 0).collect(Collectors::toList<Int>());
 *
 * groupingBy and toMap return a LinkedHashMap (MYT-585): groups and entries
 * appear in the order of the first element with that key. partitioningBy
 * keeps a HashMap with the two keys false and true.
 *
 * This file imports collections, and nothing in the library imports it, so it
 * adds no import cycle (see the rule in Stream.mt).
 */
import * from "Collector.mt";
import * from "../collections/ArrayList.mt";
import * from "../collections/HashSet.mt";
import * from "../collections/HashMap.mt";
import * from "../collections/LinkedHashMap.mt";
import * from "../interfaces/List.mt";
import * from "../interfaces/Set.mt";
import * from "../interfaces/Map.mt";
import * from "../functional/Function.mt";
import * from "../functional/Predicate.mt";
import * from "../primitives/Int.mt";
import * from "../primitives/Bool.mt";
import * from "../primitives/String.mt";
import * from "../exceptions/IllegalArgumentException.mt";
import * from "../exceptions/IllegalStateException.mt";

class Collectors {
    // The elements, in order, in a new ArrayList.
    public static function <T> toList(): Collector<T, List<T>> {
        return new ToListCollector<T>();
    }

    // The distinct elements in a new HashSet.
    public static function <T> toSet(): Collector<T, Set<T>> {
        return new ToSetCollector<T>();
    }

    // keyFn(x) -> valueFn(x) in a new HashMap; a duplicate key throws
    // IllegalStateException.
    public static function <T, K, V> toMap(Function<T, K> keyFn, Function<T, V> valueFn): Collector<T, Map<K, V>> {
        if (keyFn == null || valueFn == null) {
            throw new IllegalArgumentException("Collectors.toMap: functions cannot be null");
        }
        return new ToMapCollector<T, K, V>(keyFn, valueFn);
    }

    // keyFn(x) -> the elements with that key, in encounter order.
    public static function <T, K> groupingBy(Function<T, K> keyFn): Collector<T, Map<K, List<T>>> {
        if (keyFn == null) {
            throw new IllegalArgumentException("Collectors.groupingBy: keyFn cannot be null");
        }
        return new GroupingCollector<T, K>(keyFn);
    }

    // true -> the elements the predicate accepts, false -> the others. Both keys
    // are always present.
    public static function <T> partitioningBy(Predicate<T> predicate): Collector<T, Map<Bool, List<T>>> {
        if (predicate == null) {
            throw new IllegalArgumentException("Collectors.partitioningBy: predicate cannot be null");
        }
        return new PartitioningCollector<T>(predicate);
    }

    // The number of elements.
    public static function <T> counting(): Collector<T, Int> {
        return new CountingCollector<T>();
    }

    // The elements' toString() joined with separator; "" when empty.
    public static function <T> joining(string separator): Collector<T, String> {
        return new JoiningCollector<T>(separator);
    }
}

// Shared single-use rule: accumulate or finish after finish throws.
class CollectorUse {
    public static function check(bool finished): void {
        if (finished) {
            throw new IllegalStateException("Collector has already been used; each Collectors call returns a single-use collector");
        }
    }
}

class ToListCollector<T> implements Collector<T, List<T>> {
    ArrayList<T> items;
    bool finished;
    constructor() { this.items = new ArrayList<T>(); this.finished = false; }
    public function accumulate(T item): void {
        CollectorUse::check(this.finished);
        this.items.add(item);
    }
    public function finish(): List<T> {
        CollectorUse::check(this.finished);
        this.finished = true;
        return this.items;
    }
}

class ToSetCollector<T> implements Collector<T, Set<T>> {
    HashSet<T> items;
    bool finished;
    constructor() { this.items = new HashSet<T>(); this.finished = false; }
    public function accumulate(T item): void {
        CollectorUse::check(this.finished);
        this.items.add(item);
    }
    public function finish(): Set<T> {
        CollectorUse::check(this.finished);
        this.finished = true;
        return this.items;
    }
}

class ToMapCollector<T, K, V> implements Collector<T, Map<K, V>> {
    Function<T, K> keyFn;
    Function<T, V> valueFn;
    LinkedHashMap<K, V> result;
    bool finished;
    constructor(Function<T, K> keyFn, Function<T, V> valueFn) {
        this.keyFn = keyFn;
        this.valueFn = valueFn;
        this.result = new LinkedHashMap<K, V>();
        this.finished = false;
    }
    public function accumulate(T item): void {
        CollectorUse::check(this.finished);
        K key = this.keyFn.apply(item);
        if (this.result.containsKey(key)) {
            throw new IllegalStateException("Collectors.toMap: duplicate key " + key.toString());
        }
        this.result.put(key, this.valueFn.apply(item));
    }
    public function finish(): Map<K, V> {
        CollectorUse::check(this.finished);
        this.finished = true;
        return this.result;
    }
}

class GroupingCollector<T, K> implements Collector<T, Map<K, List<T>>> {
    Function<T, K> keyFn;
    LinkedHashMap<K, List<T>> groups;
    bool finished;
    constructor(Function<T, K> keyFn) {
        this.keyFn = keyFn;
        this.groups = new LinkedHashMap<K, List<T>>();
        this.finished = false;
    }
    public function accumulate(T item): void {
        CollectorUse::check(this.finished);
        K key = this.keyFn.apply(item);
        List<T> group = this.groups.get(key);
        if (group == null) {
            group = new ArrayList<T>();
            this.groups.put(key, group);
        }
        group.add(item);
    }
    public function finish(): Map<K, List<T>> {
        CollectorUse::check(this.finished);
        this.finished = true;
        return this.groups;
    }
}

class PartitioningCollector<T> implements Collector<T, Map<Bool, List<T>>> {
    Predicate<T> predicate;
    ArrayList<T> accepted;
    ArrayList<T> rejected;
    bool finished;
    constructor(Predicate<T> predicate) {
        this.predicate = predicate;
        this.accepted = new ArrayList<T>();
        this.rejected = new ArrayList<T>();
        this.finished = false;
    }
    public function accumulate(T item): void {
        CollectorUse::check(this.finished);
        if (this.predicate.test(item)) {
            this.accepted.add(item);
        } else {
            this.rejected.add(item);
        }
    }
    public function finish(): Map<Bool, List<T>> {
        CollectorUse::check(this.finished);
        this.finished = true;
        HashMap<Bool, List<T>> result = new HashMap<Bool, List<T>>();
        result.put(new Bool(true), this.accepted);
        result.put(new Bool(false), this.rejected);
        return result;
    }
}

class CountingCollector<T> implements Collector<T, Int> {
    int count;
    bool finished;
    constructor() { this.count = 0; this.finished = false; }
    public function accumulate(T item): void {
        CollectorUse::check(this.finished);
        this.count = this.count + 1;
    }
    public function finish(): Int {
        CollectorUse::check(this.finished);
        this.finished = true;
        return new Int(this.count);
    }
}

class JoiningCollector<T> implements Collector<T, String> {
    string separator;
    string text;
    bool any;
    bool finished;
    constructor(string separator) {
        this.separator = separator;
        this.text = "";
        this.any = false;
        this.finished = false;
    }
    public function accumulate(T item): void {
        CollectorUse::check(this.finished);
        if (this.any) {
            this.text = this.text + this.separator;
        }
        this.text = this.text + item.toString();
        this.any = true;
    }
    public function finish(): String {
        CollectorUse::check(this.finished);
        this.finished = true;
        return new String(this.text);
    }
}

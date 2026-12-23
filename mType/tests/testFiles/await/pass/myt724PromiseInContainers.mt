// MYT-724: the collections call equals, hashCode and toString on their
// elements; a promise answered none of them.
import * from "../../lib/collections/ArrayList.mt";
import * from "../../lib/collections/HashSet.mt";
import * from "../../lib/collections/HashMap.mt";
import * from "../../lib/primitives/Int.mt";

class Done {
    public int n;
    public constructor(int n) { this.n = n; }
    public function toString(): string { return "Done " + this.n; }
}

class Job {
    public constructor() { }
    public function async make(int n): Promise<Done> { return new Done(n); }
    public function async count(int n): Promise<Int> { return n; }
}

class Hold<X> {
    private X item;
    public constructor(X item) { this.item = item; }
    public function holds(X other): bool { return this.item.equals(other); }
    public function text(): string { return this.item.toString(); }
    public function stable(): bool { return this.item.hashCode() == this.item.hashCode(); }
}

function async main(): Promise<Done> {
    Job job = new Job();
    Promise<Done> p = job.make(1);
    Promise<Done> q = job.make(2);

    ArrayList<Promise<Done>> list = new ArrayList<Promise<Done>>();
    list.add(p);
    print("list: " + list.contains(p) + " " + list.contains(q) + " " + list.indexOf(q) + " " + list.toString());

    HashSet<Promise<Done>> set = new HashSet<Promise<Done>>();
    set.add(p);
    set.add(p);
    set.add(q);
    print("set: " + set.size() + " " + set.contains(q));

    HashMap<Promise<Done>, Int> map = new HashMap<Promise<Done>, Int>();
    map.put(p, 1);
    map.put(q, 2);
    map.put(p, 3);
    print("map: " + map.size() + " " + map.get(p) + " " + map.get(q));

    Hold<Promise<Done>> hold = new Hold<Promise<Done>>(p);
    print("generic: " + hold.holds(p) + " " + hold.holds(q) + " " + hold.text() + " " + hold.stable());
    return new Done(0);
}

main();

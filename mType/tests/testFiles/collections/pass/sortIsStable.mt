// MYT-576: the shared sort is stable - records sorted by key keep their input
// order within equal keys - for List.sort, sortWith and Stream.sortedWith.
import * from "../../lib/collections/ArrayList.mt";
import * from "../../lib/collections/LinkedList.mt";
import * from "../../lib/functional/Comparators.mt";
import * from "../../lib/primitives/Int.mt";

class Rec {
    public int key;
    public int seq;
    constructor(int key, int seq) { this.key = key; this.seq = seq; }
    public function toString(): string { return this.key + "/" + this.seq; }
}

ArrayList<Rec> rs = new ArrayList<Rec>();
LinkedList<Rec> ls = new LinkedList<Rec>();
int[] keys = [2, 1, 2, 0, 1, 2, 0, 1];
for (int i = 0; i < keys.length; i++) {
    rs.add(new Rec(keys[i], i));
    ls.add(new Rec(keys[i], i));
}
rs.sort(Comparators::comparing<Rec, Int>(r -> new Int(r.key)));
ls.sortWith((a, b) -> a.key - b.key);
print("ArrayList.sort: " + rs.toString());
print("LinkedList.sortWith: " + ls.toString());

ArrayList<Rec> big = new ArrayList<Rec>();
for (int i = 0; i < 100; i++) {
    big.add(new Rec(i % 3, i));
}
Rec[] sorted = big.stream().sortedWith((a, b) -> a.key - b.key).toArray();
bool stable = true;
for (int i = 1; i < sorted.length; i++) {
    if (sorted[i - 1].key == sorted[i].key && sorted[i - 1].seq > sorted[i].seq) {
        stable = false;
    }
}
print("100 records over 3 keys stay in input order: " + stable + ", first " + sorted[0].toString() + ", last " + sorted[99].toString());

// Expected output:
// ArrayList.sort: [0/3, 0/6, 1/1, 1/4, 1/7, 2/0, 2/2, 2/5]
// LinkedList.sortWith: [0/3, 0/6, 1/1, 1/4, 1/7, 2/0, 2/2, 2/5]
// 100 records over 3 keys stay in input order: true, first 0/0, last 2/98

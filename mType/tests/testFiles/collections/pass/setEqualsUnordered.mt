// MYT-573: AbstractSet.equals is unordered (same elements, any insertion
// order), for store-backed (Int) and script-backed (user class) sets, and its
// hashCode (sum of element hashes) agrees with it.
import * from "../../lib/collections/HashSet.mt";
import * from "../../lib/collections/ArrayList.mt";
import * from "../../lib/interfaces/Set.mt";
import * from "../../lib/primitives/Int.mt";

class Pt {
    int x;
    int y;
    constructor(int x, int y) { this.x = x; this.y = y; }
    public function hashCode(): int { return this.x * 31 + this.y; }
    public function equals(Pt other): bool { return this.x == other.x && this.y == other.y; }
}

HashSet<Int> a = new HashSet<Int>();
HashSet<Int> b = new HashSet<Int>();
a.add(new Int(1)); a.add(new Int(2)); a.add(new Int(3));
b.add(new Int(3)); b.add(new Int(1)); b.add(new Int(2));
print("int sets equal: " + a.equals(b) + ", hashes equal: " + (a.hashCode() == b.hashCode()));
b.remove(new Int(2));
print("after remove: " + a.equals(b));
b.add(new Int(4));
print("same size, other element: " + a.equals(b));

HashSet<Pt> p = new HashSet<Pt>();
HashSet<Pt> q = new HashSet<Pt>();
p.add(new Pt(1, 2)); p.add(new Pt(3, 4));
q.add(new Pt(3, 4)); q.add(new Pt(1, 2));
Set<Pt> sp = p;
Set<Pt> sq = q;
print("user sets equal via Set: " + sp.equals(sq) + ", hashes equal: " + (sp.hashCode() == sq.hashCode()));

ArrayList<Int> list = new ArrayList<Int>();
list.add(new Int(1)); list.add(new Int(2)); list.add(new Int(3));
print("set equals list: " + a.equals(list));

// Expected output:
// int sets equal: true, hashes equal: true
// after remove: false
// same size, other element: false
// user sets equal via Set: true, hashes equal: true
// set equals list: false

// MYT-582 hot variant: sorted(cmp), reduce(identity, op) and add(index, item)
// 600 times each through interface-typed receivers, so the inline caches and
// the JIT see both arities of each name. Inner streams hold 4 elements (under
// the MYT-254 threshold).
import * from "../../lib/collections/ArrayList.mt";
import * from "../../lib/interfaces/List.mt";
import * from "../../lib/stream/Streams.mt";
import * from "../../lib/primitives/Int.mt";

function round(int i): int {
    Int[] data = [i, 3, 1, 2];
    Stream<Int> s = Streams::of<Int>(data);
    Int[] sorted = s.sorted((a, b) -> a.getValue() - b.getValue()).toArray();
    Stream<Int> t = Streams::of<Int>(data);
    Int total = t.reduce(0, (a, b) -> a + b);
    Stream<Int> u = Streams::of<Int>(data);
    Int? folded = u.reduce((a, b) -> a + b);
    List<Int> xs = new ArrayList<Int>();
    xs.add(9);
    xs.add(0, 8);
    xs.add(1, sorted[0]);
    int extra = 0;
    if (folded != null) { extra = folded.getValue(); }
    return sorted[3].getValue() + total.getValue() + extra + xs.get(1).getValue() + xs.size();
}

int sum = 0;
for (int i = 0; i < 600; i = i + 1) {
    sum = sum + round(i);
}
print(sum);

// Expected output:
// 548705

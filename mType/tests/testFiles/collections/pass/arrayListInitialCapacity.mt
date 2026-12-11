// MYT-574: ArrayList(int initialCapacity). Capacity 0 is allowed (resize grows
// from 0, MYT-571); a negative capacity throws IllegalArgumentException.
import * from "../../lib/collections/ArrayList.mt";
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/exceptions/IllegalArgumentException.mt";

ArrayList<Int> big = new ArrayList<Int>(1000);
for (int i = 0; i < 1000; i++) {
    big.add(new Int(i));
}
print("presized: " + big.size() + ", last " + big.last().getValue());

ArrayList<Int> zero = new ArrayList<Int>(0);
zero.add(new Int(7));
zero.add(new Int(8));
print("from capacity 0: " + zero.toString());

try {
    ArrayList<Int> bad = new ArrayList<Int>(-1);
    print("no exception " + bad.size());
} catch (IllegalArgumentException e) {
    print("negative: " + e.getMessage());
}

// Expected output:
// presized: 1000, last 999
// from capacity 0: [7, 8]
// negative: ArrayList: initial capacity must not be negative, was -1

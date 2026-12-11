// MYT-588: Arrays::copyOf truncates or pads with null, copyOfRange copies
// [from, to), fill sets every slot, indexOf finds the first equal element.
import * from "../../lib/utils/Arrays.mt";
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/exceptions/IndexOutOfBoundsException.mt";

Int[] xs = [5, 6, 7, 8];
Int[] shorter = Arrays::copyOf<Int>(xs, 2);
Int[] longer = Arrays::copyOf<Int>(xs, 6);
print("copyOf 2: " + shorter.length + " last " + shorter[1] + "; copyOf 6: " + longer.length + " slot 4 null " + (longer[4] == null));
Int[] mid = Arrays::copyOfRange<Int>(xs, 1, 3);
print("copyOfRange 1..3: " + mid[0] + "," + mid[1]);
try {
    Arrays::copyOfRange<Int>(xs, 3, 9);
} catch (IndexOutOfBoundsException e) {
    print(e.getMessage());
}
print("indexOf 7: " + Arrays::indexOf<Int>(xs, 7) + ", indexOf 1: " + Arrays::indexOf<Int>(xs, 1));
Arrays::fill<Int>(xs, 0);
print("filled: " + xs[0] + xs[1] + xs[2] + xs[3]);

// Expected output:
// copyOf 2: 2 last 6; copyOf 6: 6 slot 4 null true
// copyOfRange 1..3: 6,7
// Arrays.copyOfRange: range [3, 9) out of bounds for length 4
// indexOf 7: 2, indexOf 1: -1
// filled: 0000

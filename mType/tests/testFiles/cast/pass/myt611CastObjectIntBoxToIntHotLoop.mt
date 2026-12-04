// MYT-611: `(int)` of an Object holding an Int box in JIT-compiled code. The
// result indexes an array and takes part in arithmetic; `pick` is compiled
// after 100 calls.
import * from "../../lib/primitives/Int.mt";

int[] arr = [10, 20, 30, 40, 50];

function pick(Object o): int {
    int x = (int) o;
    return arr[x] + x;
}

int total = 0;
for (int r = 0; r < 300; r = r + 1) {
    total = total + pick(new Int(r % 5));
}
print(total);
print(pick(new Int(4)));

// Expected output:
// 9600
// 54

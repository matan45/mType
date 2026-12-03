// MYT-608: an out-of-bounds read inside an OSR-compiled loop is caught by a
// try/catch in the same function, and the catch sees the loop's current
// locals: n counts the 2999 iterations that ran. The JIT used to read past
// the end; a fault leaving an OSR loop also restored the locals from OSR
// entry (back-edge 500), so n would have been stale.
import * from "../../lib/exceptions/Exception.mt";

function f(): void {
    int[] arr = new int[2];
    int n = 0;
    try {
        for (int r = 0; r < 3000; r = r + 1) {
            int i = 0;
            if (r == 2999) { i = 5; }
            n = n + arr[i] + 1;
        }
    } catch (Exception e) {
        print(e.getMessage());
    }
    print(n);
}

f();

// Expected output:
// Array index out of bounds: 5 for array of size 2
// 2999

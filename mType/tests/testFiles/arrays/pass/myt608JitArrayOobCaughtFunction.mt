// MYT-608: an out-of-bounds read inside a JIT-compiled function (compiled
// after 100 calls) leaves the function with the interpreter's exception, and
// the caller catches it. Every 50th call reads index 2 of a 2-element array.
import * from "../../lib/exceptions/Exception.mt";

class Num {
    public int v;
    public constructor(int v) { this.v = v; }
}

function at(Num[] arr, int i): Num {
    return arr[i];
}

Num[] arr = new Num[2];
arr[0] = new Num(1);
arr[1] = new Num(2);
int sum = 0;
int failed = 0;
string last = "";
for (int r = 0; r < 300; r = r + 1) {
    int i = r % 2;
    if (r % 50 == 49) { i = 2; }
    try {
        sum = sum + at(arr, i).v;
    } catch (Exception e) {
        failed = failed + 1;
        last = e.getMessage();
    }
}
print(sum);
print(failed);
print(last);

// Expected output:
// 438
// 6
// Array index out of bounds: 2 for array of size 2

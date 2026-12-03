// MYT-608: `arr[i].x` on an object array of 16+ elements (SoA storage) is
// bounds-checked in JIT-compiled code too. `xAt` is compiled after 100
// calls; the 300th call reads index 16 and the caller catches the error.
import * from "../../lib/exceptions/Exception.mt";

class Pt {
    public int x;
    public constructor(int x) { this.x = x; }
}

function xAt(Pt[] pts, int i): int {
    return pts[i].x;
}

Pt[] pts = new Pt[16];
for (int k = 0; k < 16; k = k + 1) {
    pts[k] = new Pt(k);
}
int sum = 0;
string last = "";
for (int r = 0; r < 300; r = r + 1) {
    int i = r % 16;
    if (r == 299) { i = 16; }
    try {
        sum = sum + xAt(pts, i);
    } catch (Exception e) {
        last = e.getMessage();
    }
}
print(sum);
print(last);

// Expected output:
// 2215
// Array index out of bounds: 16 for array of size 16

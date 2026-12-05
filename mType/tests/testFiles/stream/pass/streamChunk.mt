// MYT-579: chunk(n) yields arrays of n elements, the last one shorter.
import * from "../../lib/stream/Stream.mt";
import * from "../../lib/stream/Streams.mt";
import * from "../../lib/primitives/Int.mt";

string out = "";
Streams::range(1, 8).chunk(3).forEach(c -> {
    string part = "";
    for (int i = 0; i < c.length; i++) {
        part = part + c[i].getValue();
    }
    out = out + "[" + part + "]";
});
print(out);
print("exact chunks: " + Streams::range(0, 6).chunk(2).count() + ", one big: " + Streams::range(0, 6).chunk(100).count() + ", empty: " + Streams::empty<Int>().chunk(2).count());

// Expected output:
// [123][456][7]
// exact chunks: 3, one big: 1, empty: 0

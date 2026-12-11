// MYT-579: zip pairs the elements of two streams in step through a combiner.
import * from "../../lib/stream/Stream.mt";
import * from "../../lib/stream/Streams.mt";
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/String.mt";

Int[] a = [new Int(1), new Int(2), new Int(3)];
String[] b = [new String("one"), new String("two"), new String("three")];
print(Streams::of<Int>(a).zip<String, String>(Streams::of<String>(b), (n, w) -> new String(n.getValue() + "=" + w.getValue())).joinToString(", "));
print("sums: " + Streams::of<Int>(a).zip<Int, Int>(Streams::of<Int>(a), (x, y) -> new Int(x.getValue() + y.getValue())).joinToString(" "));

// Expected output:
// 1=one, 2=two, 3=three
// sums: 2 4 6

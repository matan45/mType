// MYT-577: sumInt / sumFloat accumulate in a primitive and return a primitive;
// 0 on an empty stream.
import * from "../../lib/stream/Stream.mt";
import * from "../../lib/stream/Streams.mt";
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/Float.mt";
import * from "../../lib/primitives/String.mt";

Int[] nums = [new Int(3), new Int(4), new Int(5)];
int s = Streams::of<Int>(nums).sumInt(x -> x.getValue());
print("sumInt " + s);
String[] words = [new String("ab"), new String("cde")];
print("sumInt of lengths " + Streams::of<String>(words).sumInt(w -> w.length()));
Float[] prices = [new Float(1.5), new Float(2.25)];
float total = Streams::of<Float>(prices).sumFloat(p -> p.getValue());
print("sumFloat " + total);
print("empty sums " + Streams::empty<Int>().sumInt(x -> x.getValue()) + " " + Streams::empty<Float>().sumFloat(p -> p.getValue()));

// Expected output:
// sumInt 12
// sumInt of lengths 5
// sumFloat 3.75
// empty sums 0 0

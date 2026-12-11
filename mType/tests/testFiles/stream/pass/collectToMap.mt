// MYT-578: Collectors::toMap(keyFn, valueFn) builds a map from the elements.
import * from "../../lib/interfaces/Map.mt";
import * from "../../lib/stream/Stream.mt";
import * from "../../lib/stream/Streams.mt";
import * from "../../lib/stream/Collectors.mt";
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/String.mt";

String[] words = [new String("pear"), new String("fig"), new String("banana")];
Map<String, Int> lengths = Streams::of<String>(words).collect(Collectors::toMap<String, String, Int>(w -> w, w -> new Int(w.length())));
print("size " + lengths.size() + ", fig " + lengths.get(new String("fig")).getValue() + ", banana " + lengths.get(new String("banana")).getValue());
Map<Int, String> byLength = Streams::of<String>(words).collect(Collectors::toMap<String, Int, String>(w -> new Int(w.length()), w -> w));
print("4 -> " + byLength.get(new Int(4)) + ", 6 -> " + byLength.get(new Int(6)));
Map<String, Int> none = Streams::empty<String>().collect(Collectors::toMap<String, String, Int>(w -> w, w -> new Int(0)));
print("empty " + none.isEmpty());

// Expected output:
// size 3, fig 3, banana 6
// 4 -> pear, 6 -> banana
// empty true

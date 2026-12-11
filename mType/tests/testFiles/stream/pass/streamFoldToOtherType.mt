// MYT-577: fold(identity, accumulator) reduces to a type other than the element
// type, here Int elements to a String and String elements to an Int.
import * from "../../lib/stream/Stream.mt";
import * from "../../lib/stream/Streams.mt";
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/String.mt";

Int[] nums = [new Int(1), new Int(2), new Int(3)];
String joined = Streams::of<Int>(nums).fold<String>(new String(">"), (acc, x) -> new String(acc.getValue() + x.getValue()));
print("ints to string: " + joined);

String[] words = [new String("ab"), new String("cde"), new String("")];
Int totalLength = Streams::of<String>(words).fold<Int>(new Int(0), (acc, w) -> new Int(acc.getValue() + w.length()));
print("string lengths: " + totalLength.getValue());

Int fromEmpty = Streams::empty<String>().fold<Int>(new Int(42), (acc, w) -> new Int(0));
print("empty gives identity: " + fromEmpty.getValue());

// Expected output:
// ints to string: >123
// string lengths: 5
// empty gives identity: 42

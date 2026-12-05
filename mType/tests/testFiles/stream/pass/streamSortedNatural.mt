// MYT-576: Stream.sorted() sorts Comparable elements in natural order (it used
// to always throw). Lazy and stable like sortedWith; Int, String and Float.
import * from "../../lib/stream/Stream.mt";
import * from "../../lib/stream/Streams.mt";
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/String.mt";

Int[] nums = [new Int(4), new Int(-2), new Int(9), new Int(0)];
string out = "";
Streams::of<Int>(nums).sorted().forEach(x -> { out = out + x.getValue() + " "; });
print("ints: " + out);

String[] words = [new String("delta"), new String("alpha"), new String("charlie"), new String("bravo")];
String[] sortedWords = Streams::of<String>(words).sorted().limit(3).toArray();
print("first three words: " + sortedWords[0] + " " + sortedWords[1] + " " + sortedWords[2]);

int peeks = 0;
Stream<Int> lazy = Streams::of<Int>(nums).peek(x -> { peeks = peeks + 1; }).sorted();
print("before terminal, peeks: " + peeks);
print("count " + lazy.count() + ", peeks " + peeks);

// Expected output:
// ints: -2 0 4 9
// first three words: alpha bravo charlie
// before terminal, peeks: 0
// count 4, peeks 4

// MYT-575 idiom: word count with merge(word, 1, sum). merge inserts the value
// when the key is absent, otherwise stores remap(old, value).
import * from "../../lib/collections/HashMap.mt";
import * from "../../lib/interfaces/Map.mt";
import * from "../../lib/collections/ArrayList.mt";
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/String.mt";

string[] words = ["the", "cat", "and", "the", "hat", "and", "the", "end"];
Map<String, Int> counts = new HashMap<String, Int>();
for (int i = 0; i < words.length; i++) {
    counts.merge(new String(words[i]), new Int(1), (a, b) -> new Int(a.getValue() + b.getValue()));
}
string[] probe = ["the", "and", "cat", "hat", "end", "dog"];
for (int i = 0; i < probe.length; i++) {
    print(probe[i] + ": " + counts.getOrDefault(new String(probe[i]), new Int(0)).getValue());
}
print("distinct words: " + counts.size());
Int? last = counts.merge(new String("cat"), new Int(10), (a, b) -> new Int(a.getValue() * b.getValue()));
if (last != null) { print("merge returns the stored value: " + last.getValue()); }

// Expected output:
// the: 3
// and: 2
// cat: 1
// hat: 1
// end: 1
// dog: 0
// distinct words: 5
// merge returns the stored value: 10

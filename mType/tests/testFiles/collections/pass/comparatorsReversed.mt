// MYT-576: Comparators::reversed flips any comparator, including one built with
// comparing.
import * from "../../lib/collections/ArrayList.mt";
import * from "../../lib/functional/Comparators.mt";
import * from "../../lib/functional/Comparator.mt";
import * from "../../lib/primitives/String.mt";
import * from "../../lib/primitives/Int.mt";

ArrayList<String> words = new ArrayList<String>();
string[] raw = ["kiwi", "fig", "banana", "plum"];
for (int i = 0; i < raw.length; i++) {
    words.add(new String(raw[i]));
}
Comparator<String> byLength = Comparators::comparing<String, Int>(s -> new Int(s.length()));
words.sort(Comparators::reversed<String>(byLength));
print("longest first: " + words.toString());
words.sort(Comparators::reversed<String>((a, b) -> a.compareTo(b)));
print("reverse alphabetical: " + words.toString());

// Expected output:
// longest first: [banana, kiwi, plum, fig]
// reverse alphabetical: [plum, kiwi, fig, banana]

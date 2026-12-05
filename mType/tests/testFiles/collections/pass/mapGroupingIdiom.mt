// MYT-575 idiom: grouping into lists with computeIfAbsent(key, k -> new list).
import * from "../../lib/collections/HashMap.mt";
import * from "../../lib/collections/ArrayList.mt";
import * from "../../lib/interfaces/Map.mt";
import * from "../../lib/interfaces/List.mt";
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/String.mt";

string[] words = ["apple", "avocado", "banana", "blueberry", "cherry", "apricot"];
Map<String, List<String>> byLetter = new HashMap<String, List<String>>();
for (int i = 0; i < words.length; i++) {
    String w = new String(words[i]);
    String first = w.substring(0, 1);
    List<String> group = byLetter.computeIfAbsent(first, k -> new ArrayList<String>());
    group.add(w);
}
string[] letters = ["a", "b", "c", "d"];
for (int i = 0; i < letters.length; i++) {
    List<String> g = byLetter.getOrDefault(new String(letters[i]), new ArrayList<String>());
    print(letters[i] + ": " + g.toString());
}

// Expected output:
// a: [apple, avocado, apricot]
// b: [banana, blueberry]
// c: [cherry]
// d: []

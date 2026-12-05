// MYT-576: String.compareTo is lexicographic by byte (it used `<` on strings,
// which fails with "LT requires numeric operands"), so strings sort in natural
// order: uppercase before lowercase, a prefix before its extensions.
import * from "../../lib/collections/ArrayList.mt";
import * from "../../lib/functional/Comparators.mt";
import * from "../../lib/primitives/String.mt";

ArrayList<String> words = new ArrayList<String>();
string[] raw = ["pear", "apple", "Banana", "app", "", "zebra", "apple"];
for (int i = 0; i < raw.length; i++) {
    words.add(new String(raw[i]));
}
words.sort(Comparators::naturalOrder<String>());
print("sorted: " + words.toString());
print("compareTo: " + new String("a").compareTo(new String("b")) + " " + new String("b").compareTo(new String("a")) + " " + new String("same").compareTo(new String("same")));

// Expected output:
// sorted: [, Banana, app, apple, apple, pear, zebra]
// compareTo: -1 1 0

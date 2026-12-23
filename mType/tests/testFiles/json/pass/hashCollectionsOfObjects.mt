// A HashMap / HashSet of a class read from JSON: its keys are found again. They
// were filed under hash 0, so get() and contains() missed every one, and an
// equal key was added a second time.

import * from "../../lib/json/Json.mt";
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/String.mt";
import * from "../../lib/collections/HashMap.mt";
import * from "../../lib/collections/HashSet.mt";
import * from "../../lib/collections/LinkedHashMap.mt";
import * from "../../lib/exceptions/IllegalArgumentException.mt";
import * from "../../lib/exceptions/RuntimeException.mt";

class Key { public int n; public constructor(int n) { this.n = n; } }
class SubKey extends Key { public constructor(int n) : super(n) {} }
class Word {
    public string text;
    public constructor(string text) { this.text = text; }
    public function equals(Object o): bool { return o isClassOf Word && ((Word) o).text == this.text; }
    public function hashCode(): int { return hashCode(this.text) + 1; }
}

HashMap<Key, Int> keys = new HashMap<Key, Int>();
for (int i = 0; i < 40; i++) { keys.put(new Key(i * 5), i); }
HashMap<Key, Int> keysBack = Json::deserializeAs(Json::serialize(keys), "HashMap");
print("plain: " + keysBack.size() + " " + keysBack.get(new Key(35)) + " " + keysBack.equals(keys) + " " + keys.equals(keysBack));
keysBack.put(new Key(35), 100);
print("updated: " + keysBack.size() + " " + keysBack.get(new Key(35)));

keys.put(new SubKey(35), 200);
HashMap<Key, Int> mixedBack = Json::deserializeAs(Json::serialize(keys), "HashMap");
print("mixed: " + mixedBack.size() + " " + mixedBack.get(new SubKey(35)) + " " + mixedBack.get(new Key(35)));

HashSet<Word> words = new HashSet<Word>();
words.add(new Word("a"));
words.add(new Word("b"));
HashSet<Word> wordsBack = Json::deserializeAs(Json::serialize(words), "HashSet");
print("set: " + wordsBack.size() + " " + wordsBack.contains(new Word("b")) + " " + wordsBack.add(new Word("a")) + " " + wordsBack.equals(words));

LinkedHashMap<Key, Int> linked = new LinkedHashMap<Key, Int>();
linked.put(new Key(2), 1);
linked.put(new SubKey(2), 2);
LinkedHashMap<Key, Int> linkedBack = Json::deserializeAs(Json::serialize(linked), "LinkedHashMap");
print("linked: " + linkedBack.size() + " " + linkedBack.get(new Key(2)) + " " + linkedBack.get(new SubKey(2)));

// A null key or element is an error the script can catch. It was left out
// without a word.
string head = "{\"__type\":\"HashMap\",\"__collection\":\"map\",\"__generics\":{\"K\":\"Int\",\"V\":\"Int\"},\"entries\":[";
try {
    HashMap<Int, Int> broken = Json::deserializeAs(head + "{\"key\":null,\"value\":1},{\"key\":3,\"value\":4}]}", "HashMap");
    print("read " + broken.size());
} catch (RuntimeException e) {
    print("null key: " + e.getMessage());
}
try {
    HashSet<Int> broken = Json::deserializeAs("{\"__type\":\"HashSet\",\"__collection\":\"set\",\"__generics\":{\"T\":\"Int\"},\"elements\":[1,null]}", "HashSet");
    print("read " + broken.size());
} catch (IllegalArgumentException e) {
    print("null element: " + e.getMessage());
}
// The last of two equal keys wins.
HashMap<Int, Int> twice = Json::deserializeAs(head + "{\"key\":3,\"value\":1},{\"key\":3,\"value\":4}]}", "HashMap");
print("twice: " + twice);

HashMap<String, Int> untyped = Json::deserializeAs("{\"__type\":\"HashMap\",\"__collection\":\"map\",\"entries\":[{\"key\":\"a\",\"value\":1}]}", "HashMap");
print("no type arguments: " + untyped.size() + " " + untyped);

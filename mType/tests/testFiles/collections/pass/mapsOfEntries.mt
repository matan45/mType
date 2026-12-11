// MYT-588: Maps::ofEntries builds an unmodifiable map in entry order (a
// LinkedHashMap underneath) and rejects a duplicate key; Maps::copyOf copies;
// reads work, every write (also merge and computeIfAbsent) throws.
import * from "../../lib/utils/Maps.mt";
import * from "../../lib/collections/HashMap.mt";
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/String.mt";
import * from "../../lib/exceptions/IllegalArgumentException.mt";
import * from "../../lib/exceptions/UnsupportedOperationException.mt";

Map<String, Int> m = Maps::ofEntries<String, Int>([Maps::entry<String, Int>("one", 1), Maps::entry<String, Int>("two", 2), Maps::entry<String, Int>("three", 3)]);
print("ofEntries: " + m.toString() + " get(two) " + m.get("two") + " getOrDefault " + m.getOrDefault("four", 4) + " keys " + m.keys().toString());
try {
    Maps::ofEntries<String, Int>([Maps::entry<String, Int>("a", 1), Maps::entry<String, Int>("a", 2)]);
} catch (IllegalArgumentException e) {
    print(e.getMessage());
}
try {
    m.merge("one", 5, (x, y) -> x + y);
} catch (UnsupportedOperationException e) {
    print(e.getMessage());
}
HashMap<String, Int> src = new HashMap<String, Int>();
src.put("k", 1);
Map<String, Int> copy = Maps::copyOf<String, Int>(src);
src.put("k", 2);
print("copyOf is a copy: " + copy.get("k") + ", equals source before change: " + copy.equals(Maps::ofEntries<String, Int>([Maps::entry<String, Int>("k", 1)])));

// Expected output:
// ofEntries: {one=1, two=2, three=3} get(two) 2 getOrDefault 4 keys [one, two, three]
// Maps.ofEntries: duplicate key a
// UnmodifiableMap.merge: the map is read-only
// copyOf is a copy: 1, equals source before change: true

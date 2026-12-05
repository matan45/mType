// MYT-575: computeIfAbsent calls its function at most once, and only when the
// key is absent; it returns the value now mapped. Int, String and user-class
// keys, class- and Map-typed receivers.
import * from "../../lib/collections/HashMap.mt";
import * from "../../lib/interfaces/Map.mt";
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/String.mt";

class Key {
    int id;
    constructor(int id) { this.id = id; }
    public function hashCode(): int { return this.id; }
    public function equals(Key other): bool { return this.id == other.id; }
}

int calls = 0;
Map<Int, Int> squares = new HashMap<Int, Int>();
for (int round = 0; round < 3; round++) {
    for (int i = 1; i <= 4; i++) {
        squares.computeIfAbsent(new Int(i), k -> {
            calls = calls + 1;
            return new Int(k.getValue() * k.getValue());
        });
    }
}
print("Int keys: calls " + calls + ", size " + squares.size() + ", 4 -> " + squares.get(new Int(4)).getValue());

int stringCalls = 0;
HashMap<String, Int> lengths = new HashMap<String, Int>();
Int first = lengths.computeIfAbsent(new String("abc"), s -> { stringCalls = stringCalls + 1; return new Int(s.length()); });
Int again = lengths.computeIfAbsent(new String("abc"), s -> { stringCalls = stringCalls + 1; return new Int(99); });
print("String keys: " + first.getValue() + " " + again.getValue() + ", calls " + stringCalls);

int keyCalls = 0;
HashMap<Key, String> names = new HashMap<Key, String>();
names.computeIfAbsent(new Key(1), k -> { keyCalls = keyCalls + 1; return new String("one"); });
names.computeIfAbsent(new Key(1), k -> { keyCalls = keyCalls + 1; return new String("uno"); });
print("user keys: " + names.get(new Key(1)) + ", calls " + keyCalls);

// Expected output:
// Int keys: calls 4, size 4, 4 -> 16
// String keys: 3 3, calls 1
// user keys: one, calls 1

import * from "../../lib/primitives/Int.mt";

import * from "../../lib/collections/ArrayList.mt";
import * from "../../lib/collections/HashMap.mt";

// A native calls back into the script (toString for string concatenation,
// a comparator, hashCode) and the callback really waits.
function async slow(int i): Promise<Int> { await delay(1); return new Int(i); }

class Label {
    private int id;
    public constructor(int id) { this.id = id; }
    public function toString(): string {
        Promise<Int> p = slow(this.id);
        return "label" + this.id;
    }
    public function hashCode(): int {
        Promise<Int> p = slow(this.id);
        return this.id;
    }
    public function equals(Object other): bool { return other isClassOf Label && ((Label) other).id == this.id; }
}

function describe(int i): string {
    Label l = new Label(i);
    string text = "<" + l + ">";
    return text + i;
}

for (int i = 0; i < 4; i++) { print(describe(i)); }

HashMap<Label, Int> map = new HashMap<Label, Int>();
for (int i = 0; i < 4; i++) { map.put(new Label(i), new Int(i * i)); }
int found = 0;
for (int i = 0; i < 4; i++) {
    Int? v = map.get(new Label(i));
    if (v != null) { found = found + v.getValue(); }
}
print(found);

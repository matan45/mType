// equals and hashCode of a class without its own read a null field the same
// whether interpreted or compiled code stored it.
class Item {
    public int id;
    public constructor(int id) { this.id = id; }
}
class Slot {
    public Item? item;
    public constructor(Item? item) { this.item = item; }
    public function set(Item? item): void { this.item = item; }
    public function clear(): void { this.item = null; }
}

Slot empty = new Slot(null);
int emptyHash = empty.hashCode();

function count(int n): string {
    int equal = 0;
    int sameHash = 0;
    int cleared = 0;
    int stored = 0;
    Slot slot = new Slot(new Item(1));
    for (int i = 0; i < n; i++) {
        if (i % 3 == 0) { slot.set(null); } else { slot.set(new Item(1)); }
        if (slot.equals(empty)) { equal++; }
        if (slot.hashCode() == emptyHash) { sameHash++; }
        slot.clear();
        if (slot.equals(empty)) { cleared++; }
        slot.item = null;
        if (slot.hashCode() == emptyHash) { stored++; }
    }
    return equal + " " + sameHash + " " + cleared + " " + stored;
}

print(count(30));
print(count(3000));

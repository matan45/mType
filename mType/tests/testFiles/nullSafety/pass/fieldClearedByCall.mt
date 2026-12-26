// MYT-749: what is known about a field ends with a store the compiler sees.
// It does not look into calls: one that clears the field, or a second
// reference to the object, gives a NullPointerException.
import * from "../../lib/exceptions/NullPointerException.mt";
class Node {
    public int v;
    public Node? next = null;
    public constructor(int v) { this.v = v; }
    public function with(Node? _o): Node { return this; }
}
function find(int v): Node? {
    if (v < 0) { return null; }
    return new Node(v);
}
function eat(Node? o): int { return o == null ? 0 : o.v; }

class Holder {
    public Node? held = null;
    public constructor() { }
    public function clear(): void { this.held = null; }
    public function afterStore(): int {
        this.held = new Node(1);
        this.clear();
        return this.held.v;
    }
    public function afterCheck(): int {
        this.held = find(2);
        if (this.held == null) { return -1; }
        this.clear();
        return this.held.v;
    }
    public function copied(): int {
        Node held = new Node(3);
        this.held = held;
        this.clear();
        return held.v;
    }
}
function throughOther(Holder a, Holder b): int {
    a.held = new Node(4);
    b.held = null;
    return a.held.v;
}
Holder holder = new Holder();
try { print(holder.afterStore()); } catch (NullPointerException _e) { print("cleared after a store"); }
try { print(holder.afterCheck()); } catch (NullPointerException _e) { print("cleared after a check"); }
print(holder.copied());
print(throughOther(holder, new Holder()));
try { print(throughOther(holder, holder)); } catch (NullPointerException _e) { print("cleared through b"); }

// MYT-608: storing null to a narrowed local ends its narrowing too: it was
// still treated as non-null after `b = null`.
class Box {
    public int value;
    public Box? next;
    public constructor(int value) { this.value = value; }
    public function get(): int { return this.value; }
}

function f(): int {
    Box? b = new Box(1);
    if (b != null) {
        b = null;
        return b.value;
    }
    return -1;
}

print(f());

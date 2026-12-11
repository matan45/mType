// MYT-608: storing to a narrowed field path ends its narrowing: after
// `this.box = null`, `this.box.value` is rejected again.
class Box {
    public int value;
    public Box? next;
    public constructor(int value) { this.value = value; }
    public function get(): int { return this.value; }
}

class Holder {
    public Box? box;
    public constructor() {}

    public function read(): int {
        if (this.box != null) {
            this.box = null;
            return this.box.value;
        }
        return -1;
    }
}

print(new Holder().read());

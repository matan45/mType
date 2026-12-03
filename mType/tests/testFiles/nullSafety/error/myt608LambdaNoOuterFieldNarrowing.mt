// MYT-608: a lambda may run after the field changed, so a null check on a
// field path outside the lambda does not narrow it inside.
class Box {
    public int value;
    public Box? next;
    public constructor(int value) { this.value = value; }
    public function get(): int { return this.value; }
}

interface Reader {
    function read(): int;
}

class Holder {
    public Box? box;
    public constructor() {}

    public function reader(): int {
        if (this.box != null) {
            Reader r = () -> this.box.value;
            return r.read();
        }
        return -1;
    }
}

print(new Holder().reader());

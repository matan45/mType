// MYT-608: a bare field name reads the field, with its declared `?`:
// calling a method on a `Box?` field without a null check is rejected.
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
        return box.get();
    }
}

print(new Holder().read());

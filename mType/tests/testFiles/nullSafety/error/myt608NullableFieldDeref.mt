// MYT-608: a field declared `Box?` is nullable when read: accessing a field
// on it without a null check is rejected (it compiled before).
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
        return this.box.value;
    }
}

print(new Holder().read());

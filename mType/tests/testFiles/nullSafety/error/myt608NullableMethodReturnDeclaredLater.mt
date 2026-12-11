// MYT-608: a method's declared `?` holds wherever the method is declared;
// before, a call compiled ahead of the method's body lost it.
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
        return this.find().value;
    }

    public function find(): Box? {
        return this.box;
    }
}

print(new Holder().read());

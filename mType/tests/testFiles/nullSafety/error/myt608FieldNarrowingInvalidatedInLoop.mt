// MYT-608: a field path the loop body stores to is not narrowed at the top
// of the loop: the store may have made it null on the previous iteration.
class Box {
    public int value;
    public Box? next;
    public constructor(int value) { this.value = value; }
    public function get(): int { return this.value; }
}

class Holder {
    public Box? box;
    public constructor() {}

    public function maybe(int i): Box? {
        if (i == 1) {
            return null;
        }
        return new Box(i);
    }

    public function sum(): int {
        int s = 0;
        if (this.box != null) {
            for (int i = 0; i < 3; i = i + 1) {
                s = s + this.box.value;
                this.box = this.maybe(i);
            }
        }
        return s;
    }
}

print(new Holder().sum());

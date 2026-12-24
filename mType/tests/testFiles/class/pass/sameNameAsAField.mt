// A field may have the name of a method of its class, and of a field of the
// parent class.
class Stack {
    protected int size;
    public constructor() { this.size = 1; }
    public function size(): int { return this.size; }
}

class Shelf extends Stack {
    protected int size;
    public constructor() : super() { this.size = 5; }
    public function own(): int { return this.size; }
}

Shelf shelf = new Shelf();
print(new Stack().size());
print(shelf.own());

// Test: Accessing a field on a nullable receiver should fail at compile time

class Box {
    public int value;
    constructor(int v) {
        this.value = v;
    }
}

function find(): Box? { return new Box(42); }
Box? b = find();
print(b.value);
print("Should not reach here");

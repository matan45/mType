// Lombok synthesis covers generic classes (MYT-728; they used to be skipped,
// and getValue() was not found).
@Getter
class Box<T> {
    private T value;
    public constructor(T value) { this.value = value; }
}

class Item {
    public int id = 3;
}

Box<Item> b = new Box<Item>(new Item());
print(b.getValue().id);

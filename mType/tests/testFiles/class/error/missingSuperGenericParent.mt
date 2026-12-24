// The parent is generic, and one of the two constructors calls it.
class Tag { public string text = "tag"; }

class Holder<T> {
    public T value;
    public constructor(T value) { this.value = value; }
}

class Box extends Holder<Tag> {
    public int size = 1;
    public constructor(Tag tag) : super(tag) { }
    public constructor(int size) { this.size = size; }
}

print(new Box(3).value.text);

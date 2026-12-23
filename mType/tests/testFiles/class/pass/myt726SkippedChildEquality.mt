// MYT-726: a class whose fields are all int gets generated equals / hashCode. A
// subclass that gets none (another field type, generic, abstract) inherited
// that pair, which ignored the subclass's own fields.
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/String.mt";

class Text extends Point {
    public string text;
    public constructor(int x, string text): super(x) { this.text = text; }
}

class Point {
    public int x;
    public constructor(int x) { this.x = x; }
}

class LongText extends Text {
    public string more;
    public constructor(int x, string text, string more): super(x, text) { this.more = more; }
}

class Counted extends Text {
    public int count;
    public constructor(int x, string text, int count): super(x, text) { this.count = count; }
}

class Holder<T> extends Point {
    public T item;
    public constructor(int x, T item): super(x) { this.item = item; }
}

abstract class Shape extends Point {
    public int sides;
    public constructor(int x, int sides): super(x) { this.sides = sides; }
}

class Square extends Shape {
    public int size;
    public constructor(int x, int sides, int size): super(x, sides) { this.size = size; }
}

class Plain extends Text {
    public constructor(int x, string text): super(x, text) { }
}

function check(string what, Object a, Object b): void {
    bool equal = a.equals(b);
    print(what + ": " + equal + " " + b.equals(a) + (equal ? " hash " + (a.hashCode() == b.hashCode()) : ""));
}

check("string child, same", new Text(1, "a"), new Text(1, "a"));
check("string child, own differs", new Text(1, "a"), new Text(1, "b"));
check("string child, parent's differs", new Text(1, "a"), new Text(2, "a"));
check("grandchild, same", new LongText(1, "a", "m"), new LongText(1, "a", "m"));
check("grandchild, own differs", new LongText(1, "a", "m"), new LongText(1, "a", "n"));
check("grandchild, middle differs", new LongText(1, "a", "m"), new LongText(1, "b", "m"));
check("int below string, same", new Counted(1, "a", 1), new Counted(1, "a", 1));
check("int below string, own differs", new Counted(1, "a", 1), new Counted(1, "a", 2));
check("int below string, middle differs", new Counted(1, "a", 1), new Counted(1, "b", 1));
check("generic child, same", new Holder<String>(1, "a"), new Holder<String>(1, "a"));
check("generic child, differs", new Holder<String>(1, "a"), new Holder<String>(1, "b"));
check("below abstract, same", new Square(1, 4, 9), new Square(1, 4, 9));
check("below abstract, middle differs", new Square(1, 4, 9), new Square(1, 5, 9));
check("below abstract, own differs", new Square(1, 4, 9), new Square(1, 4, 8));
check("no own fields, differs", new Plain(1, "a"), new Plain(1, "b"));

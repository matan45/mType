// MYT-722: a method call on a bare primitive field, own or inherited,
// instance or static, of a plain or a generic parent.
import * from "../../lib/primitives/String.mt";
import * from "../../lib/primitives/Int.mt";

class Base {
    protected string word = "base";
    protected static string tag = "tag";
}

class Own extends Base {
    private int n = 5;
    private static string label = "own";

    public function show(): string {
        return n.toString() + label.toUpperCase() + word.length() + tag.toUpperCase();
    }

    public static function showStatic(): string {
        return label.toUpperCase() + tag.length();
    }
}

class Crate<T> {
    protected string title = "crate";
    protected T item;
    public constructor(T item) { this.item = item; }
}

class IntCrate extends Crate<Int> {
    public constructor(Int i) : super(i) { }
    public function show(): string {
        return title.toUpperCase() + title.length();
    }
}

print(new Own().show());
print(Own::showStatic());
print(new IntCrate(new Int(3)).show());

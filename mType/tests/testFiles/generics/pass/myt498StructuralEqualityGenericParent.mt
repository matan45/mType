// MYT-498: structural-equality synthesis treats a generic parent as an
// in-program parent. A generic class gets no synthesized equals/hashCode, so
// its subclass gets none either (an equals over the subclass's own fields
// would ignore the parent's), as with an abstract plain parent. The parent
// was not found, so the subclass got an equals of its own fields only.
import * from "../../lib/reflect/Class.mt";

class Tag { }

class Base<T> {
    public int p;
    public constructor(int p) { this.p = p; }
}

class Sub extends Base<Tag> {
    public int q;
    public constructor(int p, int q): super(p) { this.q = q; }
}

abstract class PlainBase {
    public int p;
    public constructor(int p) { this.p = p; }
}

class PlainSub extends PlainBase {
    public int q;
    public constructor(int p, int q): super(p) { this.q = q; }
}

function declaresEquals(string cls): string {
    try {
        Class::forName(cls).getDeclaredMethod("equals", 1);
        return "declares equals";
    } catch (Exception e) {
        return "no equals of its own";
    }
}

print("Sub: " + declaresEquals("Sub"));
print("PlainSub: " + declaresEquals("PlainSub"));

// Expected output:
// Sub: no equals of its own
// PlainSub: no equals of its own

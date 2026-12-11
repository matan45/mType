// MYT-600: `(T) o` with T = Tag[] on a Num[] value throws
// ClassCastException, like `(Tag[]) o`.

class Num {
    public int v;
    public constructor(int v) { this.v = v; }
}

class Tag {
    public constructor() {}
}

class Cast {
    public static function <T> asT(Object o): T {
        return (T) o;
    }
}

Num[] a = new Num[1];
Object o = a;
Tag[] wrong = Cast::asT<Tag[]>(o);
print("unreachable");

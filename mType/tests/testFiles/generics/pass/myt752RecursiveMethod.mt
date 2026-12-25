// MYT-752: a generic method can call itself. Inside its own body it was
// "not generic", and a static one lost the type arguments of the call.
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/String.mt";

class Box<T> {
    public T item;
    public constructor(T item) { this.item = item; }
    public function kind(): string {
        return this isClassOf Box<Int> ? "Int" : this isClassOf Box<String> ? "String" : "?";
    }
}

class Deep {
    public constructor() { }
    public function <T> written(T item, int depth): Box<T> {
        if (depth == 0) { return new Box<T>(item); }
        return this.written<T>(item, depth - 1);
    }
    public function <T> inferred(T item, int depth): Box<T> {
        if (depth == 0) { return new Box<T>(item); }
        return inferred(item, depth - 1);
    }
    // Another type argument on the way down.
    public function <T> turning(T item, int depth): string {
        string here = new Box<T>(item).kind();
        if (depth == 0) { return here; }
        return here + " " + this.turning<String>(new String("s"), depth - 1);
    }
    public static function <T> withoutClass(T item, int depth): Box<T> {
        if (depth == 0) { return new Box<T>(item); }
        return withoutClass(item, depth - 1);
    }
}

Deep deep = new Deep();
print(deep.written<Int>(new Int(1), 3).kind());
print(deep.inferred(new String("a"), 3).kind());
print(deep.turning<Int>(new Int(1), 2));
print(Deep::withoutClass(new Int(1), 3).kind());
int found = 0;
for (int i = 0; i < 2000; i++) {
    if (deep.written<Int>(new Int(i), 2) isClassOf Box<Int>) { found++; }
}
print(found);

// MYT-753: a generic method called with `super.` takes its type arguments
// from the arguments and from what the call is used for, as `this.box(x)` does.
import { Int } from "../../lib/primitives/Int.mt";
import { String } from "../../lib/primitives/String.mt";

class Box<T> {
    public T? item;
    public constructor(T? item) { this.item = item; }
    public function kind(): string {
        return this isClassOf Box<Int> ? "Int" : this isClassOf Box<String> ? "String" : "?";
    }
}
class Maker<E> {
    protected E own;
    public constructor(E own) { this.own = own; }
    public function <T> box(T item): Box<T> { return new Box<T>(item); }
    public function <T> empty(): Box<T> { return new Box<T>(null); }
    public function <T> id(T item): T { return item; }
    public function <T> pair(T item, E mine): string { return new Box<T>(item).kind() + new Box<E>(mine).kind(); }
}
class Texts<F> extends Maker<String> {
    private F extra;
    public constructor(F extra) : super(new String("own")) { this.extra = extra; }
    // The parent's T is the T of this method, whatever it is.
    @Override public function <T> box(T item): Box<T> { return super.box(item); }
    // The parent names its type parameter differently.
    @Override public function <R> id(R item): R { return super.id(item); }
    public function ofOwn(): Box<String> { return super.box(this.own); }
    public function ofExtra(): Box<F> { return super.box(this.extra); }
    public function fromUse(): Box<Int> { return super.empty(); }
    public function toVariable(): string {
        Box<String> box = super.empty();
        Int number = super.id(new Int(4));
        int plain = super.id(5);
        return box.kind() + number + plain + super.box(super.id(new Int(6))).kind();
    }
    public function pairs(): string { return super.pair(this.extra, this.own) + super.pair(this.own, new String("a")); }
    public function hot(int i): bool { return super.box(new Int(i)) isClassOf Box<Int>; }
}

Texts<Int> texts = new Texts<Int>(new Int(1));
print(texts.box(new Int(2)).kind() + " " + texts.box<String>(new String("a")).kind());
print(texts.id(new String("b")) + " " + texts.id<Int>(new Int(3)));
print(texts.ofOwn().kind() + " " + texts.ofExtra().kind() + " " + texts.fromUse().kind());
print(texts.toVariable());
print(texts.pairs());
int found = 0;
for (int i = 0; i < 5000; i++) {
    if (texts.hot(i)) { found++; }
}
print(found);

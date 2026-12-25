// MYT-752: what a call is used for binds the type parameters that its
// arguments leave open, wherever the target is, not only in a declaration.
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/String.mt";

class Box<T> {
    public T? item;
    public constructor(T? item) { this.item = item; }
    public function kind(): string {
        return this isClassOf Box<Int> ? "Int" : this isClassOf Box<String> ? "String" : "?";
    }
}
class IntBox extends Box<Int> { public constructor() : super(null) { } }
function <T> empty(): Box<T> { return new Box<T>(null); }
function <T> maybe(): Box<T>? { return new Box<T>(null); }
function <T> none(): T? { return null; }
function <T> pair(): T[] { return new T[2]; }
function <A, B> second(A first): Box<B> { return new Box<B>(null); }

// A variable, also from another function, and a conditional expression.
Box<Int> box = new IntBox();
box = empty();
print(box.kind());
function reset(): void { box = empty(); }
reset();
print(box.kind());
bool yes = box.kind() == "Int";
box = yes ? empty() : box;
print(box.kind());
Box<String>? text = null;
text = maybe();
print(text != null ? text.kind() : "null");
text = second(new Int(1));
print(text != null ? text.kind() : "null");
Int? number = none();
print(number == null);
number = none();
print(number == null);
Int[] numbers = pair();
numbers = pair();
numbers[1] = new Int(4);
print(numbers[1].getValue());

// A field, set in place or declared with the value, and an element.
class Holder<T> {
    public static Box<Int> shared = empty();
    public Box<T> own = empty();
    public Box<T> second;
    public constructor() { this.second = empty(); }
    public function renew(): void { own = empty(); this.second = empty(); }
    public function made(): Box<T> { return empty(); }
    public static function <V> of(): Holder<V> { return new Holder<V>(); }
}
Holder<String> holder = new Holder<String>();
print(holder.own.kind() + " " + holder.second.kind() + " " + Holder::shared.kind());
holder.renew();
holder.second = empty();
Holder::shared = empty();
print(holder.own.kind() + " " + holder.second.kind() + " " + Holder::shared.kind());
Box<String>[] boxes = [empty(), new Box<String>(null)];
boxes[1] = empty();
print(boxes[0].kind() + " " + boxes[1].kind());

// A returned value and an argument.
function made(): Box<Int> { return empty(); }
function chosen(bool other): Box<Int> { return other ? second("x") : empty(); }
function kindOf(Box<String> given): string { return given.kind(); }
class Taker {
    public string kind;
    public constructor(Box<Int> given) { this.kind = given.kind(); }
    public function ask(Box<String> given): string { return given.kind(); }
    public static function tell(Box<Int> given): string { return given.kind(); }
}
print(made().kind() + " " + chosen(true).kind() + " " + chosen(false).kind() + " " + holder.made().kind());
print(kindOf(empty()) + " " + new Taker(empty()).kind + " " + new Taker(box).ask(empty()) + " " + Taker::tell(empty()));
holder = Holder::of();
print(holder.own.kind());

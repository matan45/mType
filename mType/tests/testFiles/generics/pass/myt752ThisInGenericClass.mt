// MYT-752: `this` in a class Node<T> is a Node<T>. It was taken for a Node of an
// unknown argument: `Box<Node<T>> b = box(this)` was refused, `Object b = box(this)`
// made a Box<Node>, and an overload for a Node<T> did not take `this`.
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/String.mt";

class Box<T> { public T item; public constructor(T item) { this.item = item; } }
interface Visitor<N> { function visit(N node): string; }
class Base<E> {
    public constructor() { }
    public function <V> boxed(V one): Box<V> { return new Box<V>(one); }
    public function asBase(): Base<E> { return this; }
}
class Node<T> extends Base<T> {
    public T value;
    public Node<T>? next = null;
    public constructor(T value) : super() { this.value = value; register(this); }
    public function typed(): Box<Node<T>> { Box<Node<T>> b = box(this); return b; }
    public function untyped(): Object { return box(this); }
    public function byMethod(): Box<Node<T>> { return this.boxed(this); }
    public function self(): Node<T> { return this; }
    public function base(): Base<T> { return this; }
    public function append(Node<T> other): Node<T> { other.next = this; return other; }
    public function linked(): Node<T> { return new Node<T>(this.value).append(this); }
    public function take(Node<T> other): string { return "node"; }
    public function take(int other): string { return "int"; }
    public function chosen(): string { return this.take(this) + " " + take(this) + " " + over(this); }
    public function accept(Visitor<Node<T>> visitor): string { return visitor.visit(this); }
    public function inLambda(): string {
        Visitor<Int> v = n -> { Box<Node<T>> b = box(this); return b isClassOf Box<Node<T>> ? "same" : "other"; };
        return v.visit(new Int(1));
    }
    public function elements(): Node<T>[] { return [this, this]; }
    public function equals(Node<T> other): bool { return this.value.equals(other.value); }
    public function equalsItself(): bool { return this.equals(this); }
}
function <T> box(T item): Box<T> { return new Box<T>(item); }
function <T> over(Node<T> node): string { return "node"; }
function over(int number): string { return "int"; }
int made = 0;
function <T> register(Node<T> node): void { made++; }

Node<String> node = new Node<String>(new String("a"));
print((node.typed() isClassOf Box<Node<String>>) + " " + (node.untyped() isClassOf Box<Node<String>>) + " "
    + (node.untyped() isClassOf Box<Node<Int>>) + " " + node.untyped().getClass().getName());
print((node.byMethod() isClassOf Box<Node<String>>) + " " + node.self().value + " " + (node.base() isClassOf Base<String>));
print(node.chosen() + " " + node.inLambda() + " " + node.accept(n -> n.value.toString()));
Node<String>? next = node.linked().next;
print((next != null ? next.value.toString() : "none") + " " + node.elements().length + " " + node.equalsItself());
int same = 0;
for (int i = 0; i < 3000; i++) { if (new Node<Int>(new Int(i)).untyped() isClassOf Box<Node<Int>>) { same++; } }
print(same);
print(made);

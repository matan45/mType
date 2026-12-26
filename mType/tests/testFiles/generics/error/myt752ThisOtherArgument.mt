// MYT-752: `this` in a class Node<T> is no Node<Int>. It used to be taken for one.
import * from "../../lib/primitives/Int.mt";
class Node<T> {
    public T value;
    public constructor(T value) { this.value = value; }
    public function numbers(): Node<Int> { return this; }
}
print(new Node<Int>(new Int(1)).numbers().value);

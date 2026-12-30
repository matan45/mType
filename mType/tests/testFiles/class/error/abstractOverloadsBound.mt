// MYT-742: as Leaf sees them, with the type arguments bound.
class Apple { }
abstract class Bag<T> {
    public abstract function put(T x): string;
    public abstract function put(T[] xs): string;
    public abstract function put(int x): string;
}
abstract class Mid<V> extends Bag<V> {
    public function put(int x): string { return "int"; }
}
class Leaf extends Mid<Apple> { }

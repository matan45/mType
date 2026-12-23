class Apple { }
class Gala extends Apple { }
interface Source<T> {
    function get(): T;
    function put(T item): void;
    function find(T? item): int;
    function <A> map(A seed): A;
}
// Redeclared with the types the `extends` clause gives. Null may be taken where
// the inherited method takes none, and the result may be non-null where it is not.
interface Finder<T> { function look(T item): T?; }
interface Apples extends Source<Apple>, Finder<Apple> {
    function get(): Apple;
    function put(Apple? item): void;
    function put(Apple item, int times): void;
    function find(Apple? item): int;
    function <B> map(B seed): B;
    function look(Apple item): Apple;
    function toString(): string;
}
class Crate implements Apples {
    public constructor() { }
    public function get(): Apple { return new Gala(); }
    public function put(Apple? item): void { print(item == null ? "nothing" : "apple"); }
    public function put(Apple item, int times): void { print(times); }
    public function find(Apple? item): int { return 7; }
    public function <C> map(C seed): C { return seed; }
    public function look(Apple item): Apple { return item; }
    public function toString(): string { return "crate"; }
}
Apples apples = new Crate();
apples.put(null);
apples.put(apples.get(), 2);
print(apples.find(null));
print(apples.look(new Gala()) isClassOf Gala);
print(apples.toString());
Source<Apple> source = apples;
source.put(new Apple());

// MYT-742: abstract overloads with the same number of parameters are told apart
// by their types, seen through the `extends` clauses in between: Leaf has one
// implementation of each. Method type parameters count by position, and the `?`
// of a type argument may be left out.
class Apple { }
class Pear { }

abstract class Bag<T> {
    public abstract function put(T x): string;
    public abstract function put(int x): string;
    public abstract function put(T x, string note): string;
    public abstract function put(int x, string note): string;
    public abstract function <A> pick(A a, T b): A;
    public abstract function <A> pick(T a, int b): A?;
}
abstract class Mid<K, T> extends Bag<T> {
    public function put(T x): string { return "Mid T"; }
    public function put(int x): string { return "Mid int"; }
}
class Leaf extends Mid<Pear, Apple> {
    public function put(int x): string { return "int"; }
    public function put(Apple x, string note): string { return "Apple " + note; }
    public function put(int x, string note): string { return "int " + note; }
    public function <B> pick(B a, Apple b): B { return a; }
    public function <C> pick(Apple a, int b): C? { return null; }
}
Bag<Apple> bag = new Leaf();
print(bag.put(new Apple()));
print(bag.put(3));
print(bag.put(new Apple(), "a"));
print(bag.put(3, "b"));

abstract class Tray<T> {
    public abstract function add(T? x): string;
    public abstract function add(int x): string;
    public abstract function last(): T;
}
class Loose extends Tray<Apple?> {
    public function add(Apple? x): string { return x == null ? "none" : "one"; }
    public function add(int x): string { return "int"; }
    public function last(): Apple { return new Apple(); }
}
class Same<U> extends Tray<U?> {
    public function add(U? x): string { return x == null ? "none" : "some"; }
    public function add(int x): string { return "int"; }
    public function last(): U? { return null; }
}
class End extends Same<Apple> { }
Tray<Apple?> tray = new Loose();
print(tray.add(null));
print(tray.add(1));
tray = new End();
print(tray.last() == null);
print(tray.add(2));

abstract class Named {
    public abstract function setName(string name): void;
    public abstract function setName(string first, string last): void;
}
class Tag extends Named {
    @Getter @Setter private string name = "";
    public function setName(string first, string last): void { this.name = first + " " + last; }
}
Tag tag = new Tag();
tag.setName("x");
print(tag.getName());
tag.setName("y", "z");
print(tag.getName());

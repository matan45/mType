// MYT-752: the same in a program that does not import Int and String.
class Box<T> {
    private T? item;
    public constructor(T? item) { this.item = item; }
    public function get(): T? { return this.item; }
}
interface How<A, B> { function apply(A item): B; }
interface Maker {
    function <T> same(T item): T;
    function <T> two(T first, T second): T;
    function <T> box(T item): Box<T>;
    function <A, B> convert(A item, How<A, B> how): B;
}
class Makes implements Maker {
    public constructor() { }
    public function <T> same(T item): T { return item; }
    public function <T> two(T first, T second): T { return second; }
    public function <T> box(T item): Box<T> { return new Box<T>(item); }
    public function <A, B> convert(A item, How<A, B> how): B { return how.apply(item); }
}
class Dog {
    public int age;
    public constructor(int age) { this.age = age; }
}
function shown(Object value): string { return "" + value; }

Maker maker = new Makes();
print(maker.box(maker.box(1)).get()?.get());
print(maker.same(maker.box(2)).get());
print(maker.box(maker.box("a")).get()?.get());
print(maker.two(maker.box(1), maker.box(3)).get());
print(maker.box(4).get() == 4);
Dog dog = new Dog(maker.same(5));
Dog[] dogs = [dog, new Dog(maker.two(1, 6))];
print(dogs[maker.same(1)].age);
Object any = maker.same(7);
print(any);
any = maker.same("b");
print(shown(any) + shown(maker.same(8)));
print(maker.convert(8, x -> x + 1));
print(maker.convert(maker.same(9), x -> maker.box(x)).get());

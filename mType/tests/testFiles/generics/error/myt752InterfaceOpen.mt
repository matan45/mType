// MYT-752: neither an argument nor the use says what the T of `none` is.
import * from "../../lib/primitives/Int.mt";
class Animal { public constructor() { } public function name(): string { return "animal"; } }
class Dog extends Animal { public constructor() : super() { } @Override public function name(): string { return "dog"; } }
class Box<T> { public T? item; public constructor(T? item) { this.item = item; } }
interface Maker { function <T> box(T item): Box<T>; function <T> none(): Box<T>; }
class Boxes implements Maker {
    public constructor() { }
    public function <T> box(T item): Box<T> { return new Box<T>(item); }
    public function <T> none(): Box<T> { return new Box<T>(null); }
}
Maker maker = new Boxes();
print(maker.none().item == null);

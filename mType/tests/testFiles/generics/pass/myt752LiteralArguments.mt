// MYT-752: a literal is built as the parameter's type, so `first([1, 2])` for a
// `T[]` is a `first<Int>`, and `opt(null, 4)` for `T?` and `T` an `opt<Int>`: there
// is no `int?`. Both were errors.
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/String.mt";

class Animal { public constructor() { } public function name(): string { return "animal"; } }
class Dog extends Animal { public constructor() : super() { } @Override public function name(): string { return "dog"; } }
class Box<T> {
    public T? item;
    public constructor(T? item) { this.item = item; }
    public function kind(): string {
        return this isClassOf Box<Int> ? "Int" : this isClassOf Box<Animal> ? "Animal" : this isClassOf Box<Dog> ? "Dog" : "?";
    }
}

function <T> first(T[] items): T { return items[0]; }
function <T> wrapped(T[] items): Box<T> { return new Box<T>(items[0]); }
function <T> grid(T[][] rows): Box<T> { return new Box<T>(rows[1][0]); }
function <T> opt(T? maybe, T other): T { return maybe == null ? other : maybe; }
function <T> boxed(T? maybe, T other): Box<T> { return new Box<T>(maybe == null ? other : maybe); }
function <T> perhaps(T one): T? { return one; }
function <T> same(T one): T { return one; }
class Firsts {
    public constructor() { }
    public function <T> wrapped(T[] items): Box<T> { return new Box<T>(items[0]); }
}

Int one = first([1, 2]);
print(one + " " + first(["x"]) + " " + first([new Dog(), new Dog()]).name());
print(wrapped([1, 2]).kind() + " " + wrapped([new Dog()]).kind() + " " + new Firsts().wrapped([3]).kind());
print(wrapped(one.getValue() == 1 ? [1] : [2, 3]).kind() + " " + grid([[1], [2]]).kind());
Box<Int> five = wrapped([5]);
print(five.item == null);
Int[] numbers = [new Int(9)];
print(first(numbers) + " " + first<Int>([8]));

Int four = opt(null, 4);
print(four + " " + opt(new Int(3), 4) + " " + opt(3, 4) + " " + opt(null, new Dog()).name());
print(boxed(null, 4).kind() + " " + boxed(5, 4).kind() + " " + boxed(null, new Dog()).kind());
Int? perhapsSix = perhaps(6);
print(perhapsSix == null);

// Where the parameter is a plain T, a literal keeps its own type.
int[] plain = same([1, 2]);
print(plain[1]);

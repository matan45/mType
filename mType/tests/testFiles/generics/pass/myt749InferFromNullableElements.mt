// The type arguments of a call come from `T?[]` and `Box<T?>` as from `T[]`
// and `Box<T>`: the `?` belongs to the parameter, not to T.
import * from "../../lib/primitives/Int.mt";
class Dog {
    public string name;
    public constructor(string name) { this.name = name; }
}
class Box<T> {
    public T value;
    public constructor(T value) { this.value = value; }
}
function <T> firstOf(T?[] values, T other): T {
    T? found = values[0];
    if (found == null) { return other; }
    return found;
}
function <T> last(T?[] values): T? { return values[values.length - 1]; }
function <T> held(Box<T?> box): T? { return box.value; }
function <T> corner(T?[][] rows): T? { return rows[0][0]; }

Int?[] some = new Int?[2];
some[1] = 4;
Int[] all = [1, 2];
print(firstOf(some, 9));
print(firstOf(all, 9));
Int? end = last(some);
print(end);
Dog? dog = last([null, new Dog("Rex")]);
if (dog != null) { print(dog.name); }
print(held(new Box<Dog?>(null)) == null);
Int?[][] rows = new Int?[1][1];
rows[0][0] = 7;
print(corner(rows));

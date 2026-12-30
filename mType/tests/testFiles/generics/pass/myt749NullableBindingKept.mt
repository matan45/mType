// MYT-749: a T that is bound by the elements of an `Int?[]` or by a
// `Box<Int?>` is an `Int?`: what the call returns may be null.
import * from "../../lib/primitives/Int.mt";
class Box<T> {
    public T value;
    public constructor(T value) { this.value = value; }
}
function <T> first(T[] all): T { return all[0]; }
function <T> open(Box<T> box): T { return box.value; }
function take(Int n): void { print(n); }
class Reader {
    public constructor() { }
    public function <T> first(T[] all): T { return all[0]; }
    public function <T> read(T[] all): T { return this.first(all); }
}
class Loud extends Reader {
    public constructor() : super() { }
    @Override
    public function <T> first(T[] all): T { return super.first(all); }
}

Int?[] some = new Int?[2];
some[1] = 4;
Int? none = first(some);
print(none == null);
print(first(some) == null);
Int?[] later = [7, null];
Int? seven = new Reader().first(later);
if (seven != null) { take(seven); }
print(new Loud().read(some) == null);
print(open(new Box<Int?>(null)) == null);
Int[] all = [1, 2];
Int one = first(all);
take(one);
take(first(all));
Int five = open(new Box<Int>(5));
take(five);
Int given = first<Int>(all);
take(given);

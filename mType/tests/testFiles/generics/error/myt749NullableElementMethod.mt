// MYT-749 error: a T bound by an `Int?` makes what is returned an `Int?`.
import * from "../../lib/primitives/Int.mt";
class Box<T> {
    public T value;
    public constructor(T value) { this.value = value; }
}
function <T> first(T[] all): T { return all[0]; }
function <T> open(Box<T> box): T { return box.value; }
function take(Int n): void { print(n); }
Int?[] some = new Int?[1];
class Reader {
    public constructor() { }
    public function <T> first(T[] all): T { return all[0]; }
    public function read(Int?[] all): Int { return this.first(all); }
}
print(new Reader().read(some));

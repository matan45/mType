// A value typed by a type parameter is an Object, and what the parameter's
// bounds are. It could be passed and returned as such, not assigned or cast.
import * from "../../lib/exceptions/Exception.mt";

interface Named { function name(): string; }
interface Src<T> { function get(): T; }
abstract class Base { public function kind(): string { return "base"; } }
class Item extends Base implements Named, Src<Item> {
    public constructor() { }
    public function name(): string { return "item"; }
    public function get(): Item { return this; }
}

class Crate<T extends Named, U extends T> {
    public T first;
    public U second;
    private Object any;
    private Named named;
    public constructor(T first, U second) {
        this.first = first;
        this.second = second;
        this.any = first;
        this.named = second;
    }
    public function names(): string {
        Named a = this.first;
        Named b = this.second;
        T c = this.second;
        Object d = this.first;
        d = this.second;
        return a.name() + b.name() + c.name() + (d == b) + (this.any == a) + this.named.name();
    }
    public function first2(): Named { return this.first; }
    public function cast(Object o): Object { Object x = (T) o; return x; }
    public function all(): string {
        Named[] list = [this.first, this.second];
        return "" + list.length;
    }
}

function <T extends Src<Item>> pull(T source): Item { Src<Item> s = source; return s.get(); }
function <T> same(T value): bool { Object o = value; return o == value; }
function <T extends Base> kind(T value): string { Base b = value; return b.kind(); }

Crate<Item, Item> crate = new Crate<Item, Item>(new Item(), new Item());
print(crate.names());
print(crate.first2().name() + " " + (crate.cast(new Item()) isClassOf Item) + " " + crate.all());
print(pull<Item>(new Item()).name() + " " + same<Item>(new Item()) + " " + kind<Item>(new Item()));

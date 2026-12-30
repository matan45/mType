// MYT-754: what a `throw` takes: a value whose type is Exception or inherits from it.
import * from "../../lib/exceptions/Exception.mt";
import * from "../../lib/exceptions/RuntimeException.mt";
import * from "../../lib/collections/ArrayList.mt";
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/String.mt";

class Tagged<T> extends Exception {
    public T tag;
    public constructor(string text, T tag) : super(text) { this.tag = tag; }
}

class Store<E extends Exception> {
    private E? last = null;
    private ArrayList<E> all = new ArrayList<E>();
    public function keep(E problem): void { this.last = problem; this.all.add(problem); }
    public function raiseLast(): void {
        E? problem = this.last;
        if (problem != null) { throw problem; }
        throw new RuntimeException("nothing kept");
    }
    public function raiseFirst(): void { throw this.all.get(0); }
    public static function <X extends Exception> raise(X problem): void { throw problem; }
}

function made(int n): Exception { return new Exception("made " + n); }

function async later(): Promise<Exception> { return new Exception("later"); }

function raise(int n): void {
    Store<RuntimeException> store = new Store<RuntimeException>();
    switch (n) {
        case 0: throw new Tagged<Int>("tagged", new Int(7));
        case 1: throw made(1);
        case 2: throw n > 5 ? new Exception("big") : new RuntimeException("small");
        case 3: store.raiseLast(); break;
        case 4: store.keep(new RuntimeException("kept")); store.raiseLast(); break;
        case 5: store.keep(new RuntimeException("first")); store.raiseFirst(); break;
        case 6: Store::raise(new Exception("static")); break;
        case 7: Object o = new Exception("cast"); throw (Exception) o;
        case 8: Exception[] many = [new Exception("element")]; throw many[0];
        default: try { raise(n - 9); } catch (Exception e) { throw e; }
    }
}

for (int i = 0; i < 11; i++) {
    try { raise(i); } catch (Exception e) { print(i + " " + e.getMessage()); }
}
try { throw await later(); } catch (Exception e) { print(e.getMessage()); }

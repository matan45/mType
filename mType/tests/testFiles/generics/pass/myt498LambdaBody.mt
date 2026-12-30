// MYT-498: inherited fields of a generic parent read and written by their
// bare names inside lambdas, with no parameter and with one. A field store
// in a lambda with a parameter wrote through slot 0 (the parameter) instead
// of `this` ("SET_FIELD requires an object instance"), for own fields too.
class Tag { }

interface Action { function run(): void; }
interface IntSink { function accept(int v): void; }

class Base<T> {
    protected int total;
    public constructor() { this.total = 0; }
}

class Acc extends Base<Tag> {
    public int own = 0;
    public constructor(): super() {}
    public function work(): string {
        Action bump = () -> { total = total + 1; };
        IntSink set = (v) -> { total = total + v; own = v; };
        bump.run();
        set.accept(40);
        bump.run();
        return total + " " + this.total + " " + own;
    }
}

print(new Acc().work());

// Expected output:
// 42 42 40

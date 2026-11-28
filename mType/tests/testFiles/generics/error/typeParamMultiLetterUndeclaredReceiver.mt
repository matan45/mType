// MYT-534: the declared-type-parameter check must not swallow genuinely
// unknown types. `Item` is Crate's type parameter, so `v.crunch()` in ok()
// compiles; `Widget` is neither a type parameter in scope nor a class, so
// `w.crunch()` in bad() must still fail at compile time.
class Fruit {
    public function crunch(string who): void {
        print("crunch: " + who);
    }
}

class Crate<Item extends Fruit> {
    Item v;
    Widget w;

    public constructor(Item x) {
        v = x;
    }

    public function ok(): void {
        v.crunch("declared param");
    }

    public function bad(): void {
        w.crunch("undeclared");
    }
}

function main(): void {
    Crate<Fruit> c = new Crate<Fruit>(new Fruit());
    c.ok();
    c.bad();
}

main();

// Expected error: Class or interface 'Widget' not found

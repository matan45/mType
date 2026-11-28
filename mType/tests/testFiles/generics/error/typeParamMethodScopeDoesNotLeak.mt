// MYT-534: a method-level type parameter is in scope only inside its own
// method. `Elem` is declared by bite(), so `e.crunch()` there compiles; in
// other() the field `stray` is typed `Elem`, which is not a type parameter in
// that scope and not a class, so `stray.crunch()` must still fail.
class Fruit {
    public function crunch(string who): void {
        print("crunch: " + who);
    }
}

class Util {
    Elem stray;

    public function <Elem extends Fruit> bite(Elem e): void {
        e.crunch("method param");
    }

    public function other(): void {
        stray.crunch("leaked");
    }
}

function main(): void {
    Util u = new Util();
    u.other();
}

main();

// Expected error: Class or interface 'Elem' not found

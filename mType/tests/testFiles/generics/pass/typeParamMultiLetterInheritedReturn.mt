// MYT-534: a subclass inherits a method returning the parent's multi-letter
// type parameter. Calling the bound's method on that return value works from
// outside both classes (the parameter is declared by an ancestor).
class Fruit {
    public function crunch(string who): void {
        print("crunch: " + who);
    }
}

class Apple extends Fruit { }

class Box<Item extends Fruit> {
    Item v;

    public constructor(Item x) {
        v = x;
    }

    public function get(): Item {
        return v;
    }
}

class Crate extends Box<Apple> {
    public constructor(Apple a) : super(a) {
    }
}

function main(): void {
    Crate c = new Crate(new Apple());
    c.get().crunch("inherited return");
}

main();

// Expected output:
// crunch: inherited return

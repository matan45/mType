// MYT-534: a method returning a multi-letter class type parameter, called
// from OUTSIDE the class, yields a receiver for the bound's methods. The raw
// name `Item` is not in main's scope; it must not reach call-site validation
// as a class name (T is skipped the same way).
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

function main(): void {
    Box<Apple> box = new Box<Apple>(new Apple());
    box.get().crunch("returned");
}

main();

// Expected output:
// crunch: returned

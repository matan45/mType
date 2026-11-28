// MYT-534: a value typed by a multi-letter class type parameter may be
// passed to a parameter typed by a concrete class (`eat(Fruit f)`), like T.
class Fruit {
    public function crunch(string who): void {
        print("crunch: " + who);
    }
}

class Apple extends Fruit { }

class Eater {
    public function eat(Fruit f): void {
        f.crunch("argument");
    }
}

class Box<Item extends Fruit> {
    Item v;

    public constructor(Item x) {
        v = x;
    }

    public function feed(Eater e): void {
        e.eat(v);
    }
}

function main(): void {
    Box<Apple> box = new Box<Apple>(new Apple());
    box.feed(new Eater());
}

main();

// Expected output:
// crunch: argument

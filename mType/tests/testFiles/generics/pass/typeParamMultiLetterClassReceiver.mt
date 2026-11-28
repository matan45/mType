// MYT-534: a receiver typed by a CLASS-level type parameter with a
// multi-letter name calls the bound's methods, exactly like single-letter T
// (typeParamBoundReceiver.mt is the single-letter control).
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

    public function m(): void {
        v.crunch("class param");
    }
}

function main(): void {
    Box<Apple> box = new Box<Apple>(new Apple());
    box.m();
}

main();

// Expected output:
// crunch: class param

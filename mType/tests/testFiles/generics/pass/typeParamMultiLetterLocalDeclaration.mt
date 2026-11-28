// MYT-534: a local variable may be declared with a multi-letter class type
// parameter as its type (`Item tmp = v;`) and used as a receiver, like `T`.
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
        Item tmp = v;
        tmp.crunch("local");
    }
}

function main(): void {
    Box<Apple> box = new Box<Apple>(new Apple());
    box.m();
}

main();

// Expected output:
// crunch: local

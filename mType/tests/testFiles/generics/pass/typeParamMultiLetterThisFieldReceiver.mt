// MYT-534: `this.v` typed by a multi-letter class type parameter is a
// receiver for the bound's methods, like `this.v` typed by T.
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
        this.v.crunch("this field");
    }
}

function main(): void {
    Box<Apple> box = new Box<Apple>(new Apple());
    box.m();
}

main();

// Expected output:
// crunch: this field

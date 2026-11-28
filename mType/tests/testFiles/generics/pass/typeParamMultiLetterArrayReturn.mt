// MYT-534: an element of an array typed by a multi-letter class type
// parameter (`Item[]`), returned to a caller outside the class, is a receiver
// for the bound's methods.
class Fruit {
    public function crunch(string who): void {
        print("crunch: " + who);
    }
}

class Shelf<Item extends Fruit> {
    Item[] items;

    public constructor(Item[] xs) {
        items = xs;
    }

    public function all(): Item[] {
        return items;
    }
}

function main(): void {
    Fruit[] fs = [new Fruit()];
    Shelf<Fruit> shelf = new Shelf<Fruit>(fs);
    shelf.all()[0].crunch("array element");
}

main();

// Expected output:
// crunch: array element

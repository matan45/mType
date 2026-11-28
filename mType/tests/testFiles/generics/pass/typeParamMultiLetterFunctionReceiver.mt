// MYT-534: a receiver typed by a FREE-FUNCTION type parameter with a
// multi-letter name calls the bound's methods, exactly like single-letter T.
class Fruit {
    public function crunch(string who): void {
        print("crunch: " + who);
    }
}

class Apple extends Fruit { }

function <Elem extends Fruit> chew(Elem e): void {
    e.crunch("function param");
}

function main(): void {
    chew<Apple>(new Apple());
}

main();

// Expected output:
// crunch: function param

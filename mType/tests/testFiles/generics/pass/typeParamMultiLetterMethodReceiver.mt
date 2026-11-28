// MYT-534: a receiver typed by a METHOD-level type parameter with a
// multi-letter name calls the bound's methods, exactly like single-letter U.
class Fruit {
    public function crunch(string who): void {
        print("crunch: " + who);
    }
}

class Apple extends Fruit { }

class Util {
    public function <Elem extends Fruit> bite(Elem e): void {
        e.crunch("method param");
    }
}

function main(): void {
    Util u = new Util();
    u.bite<Apple>(new Apple());
}

main();

// Expected output:
// crunch: method param

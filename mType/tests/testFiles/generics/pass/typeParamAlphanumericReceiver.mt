// MYT-534: a type parameter whose name mixes a letter and a digit (T1) is a
// type parameter, not a class to look up: its receiver calls the bound's
// methods like single-letter T.
class Fruit {
    public function crunch(string who): void {
        print("crunch: " + who);
    }
}

class Apple extends Fruit { }

class Tray<T1 extends Fruit> {
    T1 a;

    public constructor(T1 x) {
        a = x;
    }

    public function m(): void {
        a.crunch("T1 param");
    }
}

function main(): void {
    Tray<Apple> tray = new Tray<Apple>(new Apple());
    tray.m();
}

main();

// Expected output:
// crunch: T1 param

// MYT-533: receivers typed by a BOUNDED type parameter call the bound's
// methods, whether the parameter is declared by the class, by a method or by
// a free function. The language server completes the bound's members on them.
class Fruit {
    public function crunch(string who): void {
        print("crunch: " + who);
    }
}

class Apple extends Fruit { }

class Bag<T extends Fruit> {
    T item;

    public constructor(T i) {
        item = i;
    }

    public function eat(): void {
        item.crunch("class bound");
    }
}

class Util {
    public function <U extends Fruit> bite(U u): void {
        u.crunch("method bound");
    }
}

function <T extends Fruit> chew(T t): void {
    t.crunch("function bound");
}

function main(): void {
    Bag<Apple> bag = new Bag<Apple>(new Apple());
    bag.eat();
    Util util = new Util();
    util.bite<Apple>(new Apple());
    chew<Fruit>(new Fruit());
}

main();

// Expected output:
// crunch: class bound
// crunch: method bound
// crunch: function bound

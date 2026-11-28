// MYT-534: a lambda inside a generic method captures a parameter typed by a
// multi-letter method type parameter and calls the bound's method on it.
interface Action {
    function run(): void;
}

class Fruit {
    public function crunch(string who): void {
        print("crunch: " + who);
    }
}

class Apple extends Fruit { }

class Util {
    public function <Elem extends Fruit> later(Elem e): void {
        Action a = () -> e.crunch("lambda");
        a.run();
    }
}

function main(): void {
    Util u = new Util();
    u.later<Apple>(new Apple());
}

main();

// Expected output:
// crunch: lambda

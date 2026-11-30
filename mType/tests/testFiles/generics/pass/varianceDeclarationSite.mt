import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/String.mt";

// Declaration-site variance simulation
class ReadOnlyBox<T> {
    T value;

    public function setValue(T v): void {
        value = v;
    }

    // Only provides reading capability
    public function getValue(): T {
        return value;
    }
}

class Animal {
    String type;

    public constructor(String t) {
        type = t;
    }

    public function getType(): String {
        return type;
    }
}

// MYT-600: generic type arguments are invariant, so `ReadOnlyBox<Animal> =
// catBox` is rejected; reading through a bounded type parameter is the
// covariant use.
function <T extends Animal> readAnimal(ReadOnlyBox<T> box): Animal {
    return box.getValue();
}

class Cat extends Animal {
    public constructor() : super(new String("Cat")) {
    }
}

function main(): void {
    ReadOnlyBox<Cat> catBox = new ReadOnlyBox<Cat>();
    catBox.setValue(new Cat());

    // Declaration-site variance allows covariant reading
    Animal a = readAnimal(catBox);
    print("Type: " + a.getType());
}

main();

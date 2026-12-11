import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/String.mt";

// Unchecked type conversions
class Box<T> {
    T value;

    public function setValue(T v): void {
        value = v;
    }

    public function getValue(): T {
        return value;
    }
}

// MYT-600: generic type arguments are invariant (Box<String> is not a
// Box<Object>); a raw `Box` is the unchecked form.
class Container {
    Box box;

    public function setBox(Box b): void {
        box = b;
    }

    public function getBox(): Box {
        return box;
    }
}

function main(): void {
    Box<String> stringBox = new Box<String>();
    stringBox.setValue(new String("test"));

    // Unchecked conversion for generic assignment
    Container container = new Container();
    container.setBox(stringBox);

    Box<Object> retrieved = container.getBox();
    print("Retrieved box");
}

main();

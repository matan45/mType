// Test that String type is now allowed in generics (Pure OOP)
// This should PASS - String is now a proper object type
// MYT-630: registered; the box classes live in lib/primitives and are imported.
import * from "../../lib/primitives/String.mt";

class Container<T> {
    T value;

    public function setValue(T val): void {
        value = val;
    }

    public function getValue(): T {
        return value;
    }
}

function main(): void {
    // String is now an object type and can be used in generics!
    Container<String> stringContainer = new Container<String>();
    stringContainer.setValue(new String("test"));
    String result = stringContainer.getValue();
    print(result.toString());
}

main();

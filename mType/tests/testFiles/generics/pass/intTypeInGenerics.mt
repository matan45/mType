// Test that Int type is now allowed in generics (Pure OOP)
// This should PASS - Int is now a proper object type
// MYT-630: registered; the box classes live in lib/primitives and are imported.
import * from "../../lib/primitives/Int.mt";

class NumberContainer<T> {
    T data;

    constructor(T value) {
        data = value;
    }

    public function getData(): T {
        return data;
    }
}

function main(): void {
    // Int is now an object type and can be used in generics!
    NumberContainer<Int> intContainer = new NumberContainer<Int>(new Int(42));
    Int result = intContainer.getData();
    print(result.toString());
}

main();

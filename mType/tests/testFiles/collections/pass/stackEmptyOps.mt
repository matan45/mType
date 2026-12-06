// Test: Stack.pop() and Stack.peek() on an empty stack throw
// NoSuchElementException (MYT-571; they used to return null). The stack stays
// usable after a failed call.
import * from "../../lib/collections/Stack.mt";
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/exceptions/NoSuchElementException.mt";

function main(): void {
    Stack<Int> s = new Stack<Int>();
    print("empty: " + s.isEmpty());
    print("size: " + s.size());

    try {
        s.pop();
        print("pop empty: no throw");
    } catch (NoSuchElementException e) {
        print("pop empty throws: " + e.getMessage());
    }

    try {
        s.peek();
        print("peek empty: no throw");
    } catch (NoSuchElementException e) {
        print("peek empty throws: " + e.getMessage());
    }

    s.push(new Int(7));
    Int p2 = s.pop();
    print("pop after push: " + p2.getValue());

    try {
        s.pop();
        print("pop empty again: no throw");
    } catch (NoSuchElementException e) {
        print("pop empty again throws: " + e.getMessage());
    }
    print("size: " + s.size());
}
main();

// Expected output:
// empty: true
// size: 0
// pop empty throws: Stack.pop: stack is empty
// peek empty throws: Stack.peek: stack is empty
// pop after push: 7
// pop empty again throws: Stack.pop: stack is empty
// size: 0

// MYT-571: Stack.remove(T) removes the first occurrence in iteration order
// (top to bottom) and returns whether it found one. It used to be a stub
// that always returned false.
import * from "../../lib/collections/Stack.mt";
import * from "../../lib/primitives/Int.mt";

function show(Stack<Int> s): void {
    string line = "";
    for (Int x : s) {
        line = line + x.getValue() + " ";
    }
    print("[" + line + "] size " + s.size());
}

Stack<Int> s = new Stack<Int>();
s.push(new Int(1));
s.push(new Int(2));
s.push(new Int(3));
s.push(new Int(2));
s.push(new Int(4));
show(s);

print("remove 2: " + s.remove(new Int(2)));
show(s);
print("remove 9: " + s.remove(new Int(9)));
print("remove 4 (top): " + s.remove(new Int(4)));
print("remove 1 (bottom): " + s.remove(new Int(1)));
show(s);
print("pop: " + s.pop().getValue());
print("remove 2: " + s.remove(new Int(2)));
print("empty: " + s.isEmpty());

// Expected output:
// [4 2 3 2 1 ] size 5
// remove 2: true
// [4 3 2 1 ] size 4
// remove 9: false
// remove 4 (top): true
// remove 1 (bottom): true
// [3 2 ] size 2
// pop: 3
// remove 2: true
// empty: true

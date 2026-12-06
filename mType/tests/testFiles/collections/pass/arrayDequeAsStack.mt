// MYT-584: ArrayDeque as a stack: push/pop/peek work at the front (LIFO), and
// iteration runs from the top down.
import * from "../../lib/collections/ArrayDeque.mt";
import * from "../../lib/primitives/Int.mt";

ArrayDeque<Int> st = new ArrayDeque<Int>();
for (int i = 1; i <= 5; i++) { st.push(i); }
print("peek " + st.peek() + ", stack " + st.toString());
string popped = "";
while (st.size() > 2) { popped = popped + st.pop() + " "; }
print("popped " + popped + "left " + st.toString());

// Balanced brackets with a stack of Int codes.
function balanced(string s): bool {
    ArrayDeque<Int> open = new ArrayDeque<Int>();
    for (int i = 0; i < strLength(s); i++) {
        string c = substring(s, i, i + 1);
        if (c == "(") { open.push(1); }
        if (c == "[") { open.push(2); }
        if (c == ")" || c == "]") {
            int want = 1;
            if (c == "]") { want = 2; }
            if (open.isEmpty() || open.pop().getValue() != want) { return false; }
        }
    }
    return open.isEmpty();
}
print(balanced("([()])") + " " + balanced("(]") + " " + balanced("(("));

// Expected output:
// peek 5, stack [5, 4, 3, 2, 1]
// popped 5 4 3 left [2, 1]
// true false false

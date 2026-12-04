// MYT-566 CANARY MYT-614 (item 4): native hashCode(x) returns 0 when x is a
// value object (Int) reached through a type parameter T, so ArrayList,
// LinkedList, ArrayQueue and Stack hashCode() - which call hashCode(this.data[i])
// on a T[] - ignore Int contents: [1,2] and [3,4] both hash to 961 (31^2).
// hashCode_fn (BuiltinNatives.cpp) has no VALUE_OBJECT branch; a statically
// typed Int still hashes by value. All receivers here are class-typed.
import * from "../../lib/collections/ArrayList.mt";
import * from "../../lib/collections/LinkedList.mt";
import * from "../../lib/collections/ArrayQueue.mt";
import * from "../../lib/collections/Stack.mt";
import * from "../../lib/primitives/Int.mt";

function main(): void {
    ArrayList<Int> a1 = new ArrayList<Int>();
    a1.add(new Int(1));
    a1.add(new Int(2));
    ArrayList<Int> a2 = new ArrayList<Int>();
    a2.add(new Int(3));
    a2.add(new Int(4));
    print("ArrayList<Int> different contents hash differently: " + (a1.hashCode() != a2.hashCode()));

    LinkedList<Int> l1 = new LinkedList<Int>();
    l1.add(new Int(1));
    l1.add(new Int(2));
    LinkedList<Int> l2 = new LinkedList<Int>();
    l2.add(new Int(3));
    l2.add(new Int(4));
    print("LinkedList<Int> different contents hash differently: " + (l1.hashCode() != l2.hashCode()));

    ArrayQueue<Int> q1 = new ArrayQueue<Int>();
    q1.enqueue(new Int(1));
    q1.enqueue(new Int(2));
    ArrayQueue<Int> q2 = new ArrayQueue<Int>();
    q2.enqueue(new Int(3));
    q2.enqueue(new Int(4));
    print("ArrayQueue<Int> different contents hash differently: " + (q1.hashCode() != q2.hashCode()));

    Stack<Int> s1 = new Stack<Int>();
    s1.push(new Int(1));
    s1.push(new Int(2));
    Stack<Int> s2 = new Stack<Int>();
    s2.push(new Int(3));
    s2.push(new Int(4));
    print("Stack<Int> different contents hash differently: " + (s1.hashCode() != s2.hashCode()));
}
main();

// Expected output:
// ArrayList<Int> different contents hash differently: true
// LinkedList<Int> different contents hash differently: true
// ArrayQueue<Int> different contents hash differently: true
// Stack<Int> different contents hash differently: true

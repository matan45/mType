// MYT-614 (item 4): a list of boxed Strings hashes by its contents. The list
// hashCode() bodies call the native hashCode(element) on a T, and a boxed
// String hashed to 0 there, so every list of the same length had one hash.
import * from "../../lib/collections/ArrayList.mt";
import * from "../../lib/collections/LinkedList.mt";
import * from "../../lib/primitives/String.mt";

function arrayListOf(string a, string b): ArrayList<String> {
    ArrayList<String> xs = new ArrayList<String>();
    xs.add(new String(a));
    xs.add(new String(b));
    return xs;
}

function linkedListOf(string a, string b): LinkedList<String> {
    LinkedList<String> xs = new LinkedList<String>();
    xs.add(new String(a));
    xs.add(new String(b));
    return xs;
}

function main(): void {
    print("ArrayList, equal contents: " + (arrayListOf("x", "y").hashCode() == arrayListOf("x", "y").hashCode()));
    print("ArrayList, different contents: " + (arrayListOf("x", "y").hashCode() != arrayListOf("x", "z").hashCode()));
    print("ArrayList, different order: " + (arrayListOf("x", "y").hashCode() != arrayListOf("y", "x").hashCode()));
    print("LinkedList, equal contents: " + (linkedListOf("x", "y").hashCode() == linkedListOf("x", "y").hashCode()));
    print("LinkedList, different contents: " + (linkedListOf("x", "y").hashCode() != linkedListOf("x", "z").hashCode()));
}
main();

// Expected output:
// ArrayList, equal contents: true
// ArrayList, different contents: true
// ArrayList, different order: true
// LinkedList, equal contents: true
// LinkedList, different contents: true

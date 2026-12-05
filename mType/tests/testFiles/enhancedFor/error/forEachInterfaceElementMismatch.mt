// MYT-614 (item 1): an interface-typed source is checked like a class-typed
// one. Iterating a List<String> with an Int loop variable is a compile error;
// pinned to the element-type message so the old "class definition not found"
// cannot satisfy it.
import * from "../../lib/collections/ArrayList.mt";
import * from "../../lib/interfaces/List.mt";
import * from "../../lib/primitives/String.mt";
import * from "../../lib/primitives/Int.mt";

function main(): void {
    List<String> words = new ArrayList<String>();
    words.add(new String("hello"));
    for (Int x : words) {
        print(x.getValue());
    }
}
main();

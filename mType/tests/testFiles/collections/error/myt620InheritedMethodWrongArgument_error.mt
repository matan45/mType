// MYT-620 (item 1): a call on a subclass receiver to a method it inherits is
// checked against the declaring class's signature, seen through the subclass's
// supertype: add(T) of ArrayList<Int> takes an Int. The call resolved to
// "IntList::add/T", which no class registers, so any argument compiled.

import * from "../../lib/collections/ArrayList.mt";
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/String.mt";

class IntList extends ArrayList<Int> {
    public constructor() : super() { }
}

IntList numbers = new IntList();
numbers.add(new String("not a number"));
print(numbers.size());

// Expected error: Method 'add' parameter 1 expects Int but got String

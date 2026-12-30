// MYT-744: an interface receiver is checked like a class where a promise is meant.
import * from "../../lib/collections/ArrayList.mt";
import * from "../../lib/primitives/Int.mt";

List<Promise<Int>> list = new ArrayList<Promise<Int>>();
list.add(new Int(1));
print("unreachable");

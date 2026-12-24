// MYT-744: an interface receiver is checked like a class where a promise is meant.
import * from "../../lib/collections/ArrayList.mt";
import * from "../../lib/primitives/Int.mt";

interface Keeper { function put(Promise<Int> value): void; }
Keeper keeper = value -> print("called");
keeper.put(new Int(1));
print("unreachable");

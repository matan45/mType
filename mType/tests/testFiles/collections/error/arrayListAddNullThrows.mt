// Error (MYT-571): a null element throws IllegalArgumentException instead of
// printing and returning false. A class receiver rejects null at compile time
// (MT-E2007); an interface receiver reaches the runtime check.
import * from "../../lib/collections/ArrayList.mt";
import * from "../../lib/interfaces/List.mt";
import * from "../../lib/primitives/Int.mt";

List<Int> xs = new ArrayList<Int>();
xs.add(new Int(1));
xs.add(null);
print("should not reach");

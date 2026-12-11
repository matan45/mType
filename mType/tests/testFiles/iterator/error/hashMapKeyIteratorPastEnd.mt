// Error (MYT-571): HashMapKeyIterator (HashMap.iterator()) next() past the end
// throws NoSuchElementException. Before MYT-571 it printed an error and
// returned null.
import * from "../../lib/collections/HashMap.mt";
import * from "../../lib/Iterator.mt";
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/String.mt";

HashMap<String, Int> map = new HashMap<String, Int>();
map.put(new String("a"), new Int(1));

Iterator<String> iter = map.iterator();
iter.next();
iter.next();
print("should not reach");

// MYT-574: LinkedList.removeAll(T) was renamed removeEvery(T): it removes every
// element equal to item and returns how many. removeAll now means
// Collection.removeAll(Iterable<T>).
import * from "../../lib/collections/LinkedList.mt";
import * from "../../lib/collections/ArrayList.mt";
import * from "../../lib/primitives/String.mt";

LinkedList<String> xs = new LinkedList<String>();
xs.add(new String("a"));
xs.add(new String("dup"));
xs.add(new String("b"));
xs.add(new String("dup"));
print("removeEvery dup: " + xs.removeEvery(new String("dup")) + " -> " + xs.toString());
print("removeEvery absent: " + xs.removeEvery(new String("zzz")));

ArrayList<String> gone = new ArrayList<String>();
gone.add(new String("a"));
print("removeAll(Iterable): " + xs.removeAll(gone) + " -> " + xs.toString());

// Expected output:
// removeEvery dup: 2 -> [a, b]
// removeEvery absent: 0
// removeAll(Iterable): true -> [b]
